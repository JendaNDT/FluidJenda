#include "../Repulsion/Measure.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace Probe;

constexpr int warm=24, pitch=18, moveFrames=6, strokes=32;
double height(double frame) {
    const double t=std::max(0.,frame-warm);
    const int k=std::min(strokes,int(t/pitch));
    const double u=std::clamp((t-k*pitch)/moveFrames,0.,1.);
    const double progress=k+u*u*(3-2*u);
    return 60-1.25*std::min(progress,strokes-progress);
}

int scan(const std::string& path,int mm,int radius,int support,int steps,int hold) {
    if ((mm!=15 && mm!=10) || (radius!=38 && radius!=48) ||
        (support!=50 && support!=100) || steps<1 || steps>strokes || hold<0 || hold>600) return 2;
    const auto wall=support==50?outside:OpenVessel::Exterior::Kernel;
    ParticleLiquid water;
    if (!bath(water,mm,true,radius*.01)) return 3;
    Gauge gauge;
    const int last=warm+steps*pitch;
    auto& cup=gauge.cup;
    const auto set=[&](double f) {
        return cup.Set(shape,{.165,.135,.001*height(std::min(f,double(last)))+shape.Height()},0,edge,wall);
    };
    if (!set(0)) return 4;
    std::ofstream out(path),view(path+".bin",std::ios::binary);
    out<<"frame,base_mm,water_N,density_N,flat_N,corner_N,side_N,reference_N,volume_ml,below_ml,"
          "inner_ml,order,rms_mm_s,inside_ml,min_gap_mm,retries";
    for (int j=0;j<60;++j) out<<",z"<<j;
    out<<'\n'<<std::setprecision(12);
    const double quantum=water.Volume()*1.e6/water.Particles().size();
    for (int frame=0;frame<=last+hold;++frame) {
        double total=0,supportForce=0,flat=0,corner=0,side=0;
        int retries=0;
        while (frame/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,frame/60.-water.Time());
            for (;;) {
                gauge.flat=gauge.corner=gauge.side=0;
                if (!set((water.Time()+dt)*60)) return 4;
                if (water.Step(dt,&gauge)) break;
                if ((dt*=.5)<1.e-6) return 5;
                ++retries;
            }
            total+=water.BoundaryImpulse().z;
            supportForce+=water.BoundaryDensityImpulse().z;
            const double scale=quantum*.001/dt;
            flat+=gauge.flat*scale;
            corner+=gauge.corner*scale;
            side+=gauge.side*scale;
            for (const auto& a:water.Particles()) {
                auto p=a.position;
                if (!cup.Project(p,water.ContactRadius()) || (p-a.position).SquaredLength()>1.e-18 ||
                    cup.Contains(a.position)) {
                    std::cerr<<path<<" invalid contact or flooded cavity at "<<water.Time()<<std::endl;
                    return 6;
                }
            }
        }
        const double base=height(std::min(frame,last));
        const double draft=(water.Volume()-.33*.27*.001*base)/(.33*.27-shape.Area());
        if (draft<=0 || draft>=shape.Height()) return 7;
        std::array<int,60> bins{};
        int below=0,inner=0;
        double re=0,im=0,rms=0,gap=base;
        for (const auto& a:water.Particles()) {
            rms+=a.velocity.SquaredLength();
            const auto q=cup.Local(a.position);
            const double r=std::max(std::abs(q.x),std::abs(q.y));
            if (r>=.075 || q.z>-shape.Height()) continue;
            ++below;
            const double z=a.position.z*1000;
            gap=std::min(gap,base-z);
            if (r>=.045) continue;
            ++inner;
            if (!(z>=0 && z<60)) return 8;
            ++bins[int(z)];
            const double phase=6.283185307179586*z/mm;
            re+=std::cos(phase);im+=std::sin(phase);
        }
        if (!inner) return 8;
        out<<frame<<','<<base<<','<<60*total<<','<<60*supportForce<<','<<60*flat<<','
           <<60*corner<<','<<60*side<<','<<water.Material().SpecificWeightNPerM3()*shape.Area()*draft<<','<<water.Volume()*1.e6
           <<','<<below*quantum<<','<<inner*quantum<<','<<std::hypot(re,im)/inner
           <<','<<1000*std::sqrt(rms/water.Particles().size())<<",0,"<<gap<<','<<retries;
        for (int n:bins) out<<','<<n;
        out<<'\n';
        if (frame%2==0) slice(view,water,water.Particles().size());
        if (frame>=warm && (frame-warm)%pitch==0) {
            out.flush();
            std::cout<<path<<" frame "<<frame<<" base "<<base<<" force "<<60*total<<std::endl;
        }
    }
    out.close();view.close();
    return out && view?0:9;
}
}
int main(int argc,char** argv) {
    if (argc<5 || argc>7) return 2;
    return scan(argv[1],std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),
                argc>=6?std::stoi(argv[5]):strokes,argc==7?std::stoi(argv[6]):0);
}
