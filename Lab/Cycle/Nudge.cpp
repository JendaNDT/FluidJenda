#include "../Free/Tank.h"
#include "FluidJenda/FillSource.h"
#include <iomanip>
#include <iostream>
#include <string>

using namespace Basin;
namespace {
constexpr VesselGeometry shape{.12,.075,.015,.015,1.6};
constexpr auto edge=OpenVessel::Rim::Flush;
constexpr auto outside=OpenVessel::Exterior::HalfKernel;
constexpr double unit=3.375;
constexpr int endFrame=144;

// All branches inherit the very same water, shell pose, spin and time.
// Apply one external downward impulse to the dry shell at its centre of mass.
bool follow(const std::string& path,ParticleLiquid water,FloatingVessel body,
            std::size_t bathSize,int speed,int start)
{
    const auto initial=body.Read();
    if (!body.Start(shape,initial.centre,initial.angle,initial.velocity-.001*speed,
                    initial.speed,edge,outside)) return false;
    std::ofstream out(path),view(path+".bin",std::ios::binary);
    out<<"time_s,base_mm,angle_deg,low_mm,velocity_mm_s,bath_ml,feed_ml,inside_ml,below_ml,lip_gap_mm,water_N,stop_N,volume_ml,first_entry_s,retries\n"<<std::setprecision(12);
    double entry=-1;
    for (int frame=0;frame<=endFrame;++frame) {
        double impulse=0,stop=0;
        int retries=0;
        const double time=(frame+start)/60.;
        while (time-water.Time()>1.e-12) {
            double dt=std::min(1./480,time-water.Time());
            while (!body.Step(water,dt,true)) {
                if ((dt*=.5)<1.e-6) return false;
                ++retries;
            }
            impulse+=water.BoundaryImpulse().z;
            stop+=body.Read().supportForce*dt;
            if (entry<0) for (std::size_t i=0;i<bathSize;++i)
                if (body.Boundary().Contains(water.Particles()[i].position)) {
                    entry=water.Time()-start/60.;
                    break;
                }
        }
        const auto& c=body.Boundary();
        double nearest=1;
        int fromBath=0,fromFeed=0,below=0;
        for (std::size_t i=0;i<water.Particles().size();++i) {
            const auto p=water.Particles()[i].position,q=c.Local(p);
            if (c.Contains(p)) ++(i<bathSize?fromBath:fromFeed);
            const double r=std::max(std::abs(q.x),std::abs(q.y));
            if (r<.075 && q.z<=-.09) ++below;
            // Measured in the cup's frame, outside the rim within two spacings.
            if (i<bathSize && r>=.075 && r<=.105) nearest=std::min(nearest,-q.z);
        }
        if (nearest==1 || (!frame && fromBath)) return false;
        const double low=std::min(c.World({-.075,0,0}).z,c.World({.075,0,0}).z);
        out<<frame/60.<<','<<1000*c.World({0,0,-.09}).z<<','<<body.Read().angle/rad<<','
           <<1000*low<<','<<1000*body.Read().velocity<<','<<unit*fromBath<<','<<unit*fromFeed
           <<','<<unit*(fromFeed+fromBath)<<','<<unit*below<<','<<nearest*1000<<','<<60*impulse
           <<','<<60*stop<<','<<water.Volume()*1.e6<<','<<entry<<','<<retries<<'\n';
        if (frame%2==0) slice(view,water,bathSize);
        if (frame==endFrame) std::cout<<path<<" bath "<<unit*fromBath<<" feed "<<unit*fromFeed
            <<" low "<<low<<" entry "<<entry<<std::endl;
    }
    out.close();view.close();
    return out && view;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const int dose=std::stoi(argv[2]);
    if (dose!=405 && dose!=540 && dose!=756) return 2;
    ParticleLiquid water;
    FloatingVessel body;
    FillSource pump;
    if (!bath(water,15,true) || !body.Start(shape,{.165,.135,.1}) ||
        !body.Start(shape,{.165,.135,.15-body.CentreDepth()},0,0,0,edge,outside) ||
        !pump.Start(dose*1.e-6,180.e-6)) return 3;
    const auto bathSize=water.Particles().size();
    const int start=90+dose/3;
    for (int frame=1;frame<=start;++frame) {
        while (frame/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,frame/60.-water.Time());
            while (!body.Step(water,dt,true)) if ((dt*=.5)<1.e-6) return 4;
            if (frame>30 && !pump.Advance(water,body,dt)) return 5;
        }
    }
    if (std::abs(water.Volume()*1.e6-9342-dose)>1.e-6) return 6;
    for (int speed:{0,150,400,800}) {
        const auto file=std::string(argv[1])+"/push-"+argv[2]+"-"+std::to_string(speed)+".csv";
        if (!follow(file,water,body,bathSize,speed,start)) return 7;
    }
}
