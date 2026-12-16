#include "../Free/Tank.h"
#include "../Hold/Layer.h"
#include "FluidJenda/OpenVessel.h"
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace Basin;
constexpr double mass=2.356; // kg, v34 shell + 756 ml sealed inside
constexpr int pitch=36, travel=9, last=14*pitch;

// A sealed box. Reflect the upper half to reuse exactly the v34 underside
// contact and exterior kernel on both faces. The unused opening is at least
// 35 mm from this half, outside the 18 mm kernel. Points inside the solid
// are rejected if projection does not clear the box.
struct Block final : ParticleBoundary {
    OpenVessel lower;
    double mid=0;
    bool place(double gap) {
        mid=gap+.045;
        return lower.Set({.12,.01,.015,.08,mass},{.165,.135,gap+.09},0,
                         OpenVessel::Rim::Sphere,OpenVessel::Exterior::HalfKernel);
    }
    bool Project(Point3& p,double r) const override {
        const bool flip=p.z>mid;
        Point3 q=p;
        if (flip) q.z=2*mid-p.z;
        const double before=q.z;
        if (!lower.Project(q,r)) return false;
        if (flip) q.z=q.z==before?p.z:2*mid-q.z;
        p=q;
        return true;
    }
    WallSample SupportAt(Point3 p,double d) const override {
        const bool flip=p.z>mid;
        if (flip) p.z=2*mid-p.z;
        auto sample=lower.SupportAt(p,d);
        if (flip) sample.push.z=-sample.push.z;
        return sample;
    }
};

double target(int stage) {
    return stage==0?.02:.01+.0025*std::abs(stage-7);
}
double height(double frame,int stage) {
    if (!stage) return target(0);
    const double t=std::clamp((frame-stage*pitch)/travel,0.,1.);
    return target(stage-1)+(target(stage)-target(stage-1))*t*t*(3-2*t);
}
bool tank(ParticleLiquid& water,int radius) {
    ParticleSettings s;
    s.contactRadius=.01*radius;
    s.spacing=.01;s.upper={.33,.27,.36};
    s.mirrorWalls=true;s.smoothingHz=480;
    std::vector<LiquidParticle> samples;
    for (int k=0;k<14;++k)
    for (int j=0;j<27;++j)
    for (int i=0;i<33;++i) {
        if (k>=2 && k<11 && i>=9 && i<24 && j>=6 && j<21) continue;
        samples.push_back({Point3{i+.5,j+.5,k+.5}*.01,{}});
    }
    return water.Reset(s,std::move(samples));
}

int scan(const std::string& path,int radius,int frames,int holdStage=0) {
    const int arrival=holdStage*pitch+travel;
    const int release=holdStage?arrival+300:last;
    if ((radius!=48 && radius!=38) || frames<1 || frames>release+120) return 2;
    ParticleLiquid water;
    Block box;
    if (!tank(water,radius)) return 3;
    std::ofstream out(path),view(path+".bin",std::ios::binary);
    out<<"frame,stage,gap_mm,velocity_mm_s,bottom_N,top_N,bottom_density_N,top_density_N,"
          "water_N,below_ml,central_ml,above_ml,far_ml,rms_mm_s,total_ml,retries";
    if (holdStage)
        out<<",layer_mm_s,vertical_mm_s,outward_mm_s,lower_ml,upper_ml,on_block_ml,on_floor_ml";
    out<<'\n'<<std::setprecision(12);
    double gap=target(0),v=0;
    for (int f=0;f<=frames;++f) {
        const int stage=holdStage && f>=arrival?holdStage:(f?(f-1)/pitch:0);
        double force=0,up=0,density=0,upDensity=0;
        int retries=0;
        while (f/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,f/60.-water.Time()),z;
            for (;;) {
                z=f>release?gap+v*dt:height((water.Time()+dt)*60,stage);
                if (z<.0096 || z>=.05 || !box.place(z)) return 4;
                if (std::abs(z-gap)<=water.ContactRadius() && water.Step(dt,&box)) break;
                if ((dt*=.5)<1.e-6) return 5;
                ++retries;
            }
            gap=z;
            const double impulse=water.BoundaryImpulse().z;
            if (f>release) v+=impulse/mass-9.81*dt;
            force+=impulse;
            up+=water.UpwardImpulse();
            density+=water.BoundaryDensityImpulse().z;
            upDensity+=water.UpwardDensityImpulse();
            // Independent distance to the closed solid, after every substep.
            for (const auto& a:water.Particles()) {
                const auto p=a.position;
                const Point3 delta{std::max(0.,std::abs(p.x-.165)-.075),
                                   std::max(0.,std::abs(p.y-.135)-.075),
                                   std::max(0.,std::abs(p.z-box.mid)-.045)};
                const double r=water.ContactRadius()-1.e-10;
                if (!(delta.SquaredLength()>=r*r)) return 6;
            }
        }
        int below=0,central=0,above=0,far=0;
        double rms=0;
        Dwell::Layer layer;
        for (const auto& a:water.Particles()) {
            const auto p=a.position;
            const double r=std::max(std::abs(p.x-.165),std::abs(p.y-.135));
            if (r<.075 && p.z<gap) {
                ++below;
                if (r<.05) ++central;
                if (holdStage) layer.add(a,gap,water.ContactRadius());
            }
            if (r<.075 && p.z>gap+.09) ++above;
            if (r>.105) ++far;
            rms+=a.velocity.SquaredLength();
        }
        out<<f<<','<<stage<<','<<1000*gap<<','<<1000*v<<','<<60*up<<','<<60*(up-force)
           <<','<<60*upDensity<<','<<60*(upDensity-density)<<','<<60*force<<','<<below<<','
           <<central<<','<<above<<','<<far<<','<<1000*std::sqrt(rms/water.Particles().size())
           <<','<<water.Volume()*1.e6<<','<<retries;
        if (holdStage) {
            if (!below) return 8;
            layer.write(out);
            if (f>=arrival) Dwell::section(view,water);
        } else if (f%2==0) slice(view,water,water.Particles().size());
        out<<'\n';
        if (f%pitch==0 || f==frames) {
            out.flush();
            std::cout<<path<<" frame "<<f<<" gap "<<gap*1000<<" force "<<60*force<<std::endl;
        }
    }
    out.close();view.close();
    return out && view?0:7;
}
}
int main(int argc,char** argv) {
    if (argc==4 || argc==5) {
        const std::string mode=argv[3];
        const int stage=mode=="down"?4:mode=="up"?10:0;
        if (stage) return scan(argv[1],std::stoi(argv[2]),
            argc==5?std::stoi(argv[4]):stage*pitch+travel+420,stage);
        if (argc==5) return 2;
    }
    if (argc!=3 && argc!=4) return 2;
    return scan(argv[1],std::stoi(argv[2]),argc==4?std::stoi(argv[3]):last+120);
}
