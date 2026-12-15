#include "FluidJenda/Particles.h"
#include "../Blender/BrookBed.h"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>
#include <utility>

namespace {
using namespace Brook;
using namespace FluidJenda;

// Sample precisely the same bed vertices as BrookRun. The y and x edges
// extend by half a cell to the closed walls. Contact projects a centre above
// the interpolated bed, with vertical clearance rather than a sphere sweep.
struct Reach final : ParticleBoundary {
    std::array<double,NX*NY> z{};
    Reach() {
        for (int j=0;j<NY;++j) for (int i=0;i<NX;++i)
            z[j*NX+i]=bed(Dx*(i+.5)-2,Dx*(j+.5)-1);
    }
    Point3 Surface(double x, double y) const {
        const double a=std::clamp((x+2)/Dx-.5,0.,NX-1.);
        const double b=std::clamp((y+1)/Dx-.5,0.,NY-1.);
        const int i=std::min(static_cast<int>(a),NX-2), j=std::min(static_cast<int>(b),NY-2);
        const double u=a-i, v=b-j;
        const double* w=&z[j*NX+i];
        const double ll=w[0]*(1.-u)+w[1]*u, hh=w[NX]*(1.-u)+w[NX+1]*u;
        return {((w[1]-w[0])*(1.-v)+(w[NX+1]-w[NX])*v)/Dx,
                (hh-ll)/Dx,ll*(1.-v)+hh*v};
    }
    bool Project(Point3& p,double radius) const override {
        for (int k=0;k<4;++k) {
            const auto s=Surface(p.x,p.y);
            const double d=s.z+radius-p.z;
            if (d<=1.e-12) return true;
            const auto normal=Point3{-s.x,-s.y,1};
            p=p+normal*(d/normal.SquaredLength());
            p.x=std::clamp(p.x,-2.+radius,2.-radius);
            p.y=std::clamp(p.y,-1.+radius,1.-radius);
        }
        p.z=std::max(p.z,Surface(p.x,p.y).z+radius);
        return true;
    }
};

int run(const std::filesystem::path& out,int resolution,int iterations)
{
    if (resolution<8 || resolution>36) throw std::runtime_error("expected 8 to 36 samples/m");
    std::filesystem::create_directories(out);
    const double d=1./resolution;
    ParticleSettings settings;
    settings.spacing=d;
    settings.iterations=iterations;
    settings.lower={-2,-1,-.12};
    settings.upper={2,1,1.08};
    auto terrain=std::make_unique<Reach>();
    std::vector<LiquidParticle> particles;
    // Cumulative rounding avoids systematic bias from rounding every column
    // of an almost flat pool the same way.
    double carry=0;
    for (int j=0;j<2*resolution;++j) for (int i=0;i<4*resolution;++i) {
        const double x=d*(i+.5)-2, y=d*(j+.5)-1;
        const double floor=terrain->Surface(x,y).z;
        const double demand=std::max(0.,(x<StepX?Left:Right)-floor)/d;
        carry+=demand;
        const int n=static_cast<int>(std::floor(carry+.5));
        carry-=n;
        for (int k=0;k<n;++k) particles.push_back({{x,y,floor+(k+.5)*d},{}});
    }
    ParticleLiquid liquid;
    if (!liquid.Reset(settings,std::move(particles))) throw std::runtime_error("invalid setup");
    const auto count=liquid.Particles().size();
    std::ofstream log, xyz;
    log.exceptions(std::ios::badbit|std::ios::failbit);
    xyz.exceptions(std::ios::badbit|std::ios::failbit);
    log.open(out/"particles.csv");
    xyz.open(out/"xyz.f32",std::ios::binary);
    log<<"frame,time_s,count,spacing_m,iterations,volume_m3,kinetic_J,max_speed_m_s,interval_steps,rejected\n"
       <<std::setprecision(14);
    std::vector<float> coords(3*count);
    double minZ=1e6;
    int total=0;
    const auto begin=std::chrono::steady_clock::now();
    for (int f=0;f<=Last;++f) {
        const double t=double(f)/FPS;
        int steps=0,rejected=0;
        while (t-liquid.Time()>1.e-11) {
            double dt=std::min(t-liquid.Time(),1./(FPS*8));
            while (!liquid.Step(dt,terrain.get())) {
                ++rejected;
                dt*=.5;
                if (dt<1.e-6) throw std::runtime_error("substep failed at "+std::to_string(liquid.Time()));
            }
            ++steps;
        }
        total+=steps;
        if (liquid.Particles().size()!=count) throw std::runtime_error("lost samples");
        double speed2=0, energy=0;
        std::size_t i=0;
        for (const auto& particle:liquid.Particles()) {
            const auto& p=particle.position;
            minZ=std::min(minZ,p.z-terrain->Surface(p.x,p.y).z);
            for (double v:{p.x,p.y,p.z}) coords[i++]=static_cast<float>(v);
            speed2=std::max(speed2,particle.velocity.SquaredLength());
            energy+=particle.velocity.SquaredLength();
        }
        if (minZ<liquid.ContactRadius()-1.e-9) throw std::runtime_error("terrain penetration");
        xyz.write(reinterpret_cast<const char*>(coords.data()),coords.size()*sizeof(float));
        log<<f+1<<','<<t<<','<<count<<','<<d<<','<<iterations<<','<<liquid.Volume()<<','
           <<energy*.5*liquid.MassKg()/count<<','<<std::sqrt(speed2)<<','<<steps<<','<<rejected<<std::endl;
        if (f%6==0) std::cout<<f<<" / "<<Last<<"  "<<count<<" particles, peak "<<std::sqrt(speed2)<<std::endl;
    }
    xyz.close(); log.close();
    std::cout<<"m3 "<<liquid.Volume()<<", steps "<<total<<", wall seconds "
             <<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<'\n';
    return 0;
}
}
int main(int argc,char** argv)
{
    try {
        if (argc!=4) throw std::runtime_error("ParticleBrook OUT SAMPLES_PER_METRE ITERATIONS");
        return run(argv[1],std::stoi(argv[2]),std::stoi(argv[3]));
    } catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
