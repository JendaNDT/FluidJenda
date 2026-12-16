#include "Tank.h"
#include "FluidJenda/FillSource.h"
#include <iomanip>
#include <iostream>
#include <string>
using namespace Basin;
int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7 && argc!=9) return 2;
    const int radius=argc==9?std::stoi(argv[7]):48;
    const int extra=argc==9?std::stoi(argv[8]):0;
    if ((radius!=38 && radius!=48) || extra<0 || extra>600) return 2;
    const std::string mode=argc>=7?argv[6]:"kernel";
    if (mode!="kernel" && mode!="contact" && mode!="half") return 2;
    const auto outside=mode=="kernel"?OpenVessel::Exterior::Kernel:
                       mode=="half"?OpenVessel::Exterior::HalfKernel:OpenVessel::Exterior::Contact;
    const std::string file=argv[1];
    const int mm=std::stoi(argv[2]),target=std::stoi(argv[3]),flow=std::stoi(argv[4]),hz=std::stoi(argv[5]);
    if (target<1 || target>864 || flow<60 || flow>540 || (hz!=240 && hz!=480 && hz!=960)) return 2;
    ParticleLiquid water;
    FloatingVessel body;
    VesselGeometry g{.12,.075,.015,.015,1.6};
    FillSource pump;
    if (!bath(water,mm,true,radius*.01) || !body.Start(g,{.165,.135,.1}) ||
        !body.Start(g,{.165,.135,.15-body.CentreDepth()},0,0,0,OpenVessel::Rim::Flush,outside) ||
        !pump.Start(target*1.e-6,flow*1.e-6)) return 3;
    const auto bathSize=water.Particles().size();
    const double unit=mm*mm*mm*.001;
    if (std::abs(bathSize*unit-9342)>1.e-7) return 4;
    std::ofstream out(file),view(file+".bin",std::ios::binary);
    out<<"time_s,angle_deg,base_mm,low_mm,high_mm,delivered_ml,pending_ml,from_feed_ml,from_bath_ml,inside_ml,reserve_g,water_N,stop_N,particles,retries\n"<<std::setprecision(12);
    const int end=extra+90+(60*target+flow-1)/flow;
    std::vector<unsigned char> lastZone;
    for (int frame=0;frame<=end;++frame) {
        double reaction=0,stop=0;
        int retries=0;
        while (frame/60.-water.Time()>1.e-12) {
            double dt=std::min(1./hz,frame/60.-water.Time());
            while (!body.Step(water,dt,true)) {
                if ((dt*=.5)<1.e-6) {std::cerr<<file<<" stop "<<water.Time()<<std::endl;return 5;}
                ++retries;
            }
            if (argc==9) {
                // In the extended experiment, check each accepted pose. New
                // source particles are appended only, preserving existing IDs.
                const auto& wall=body.Boundary();
                lastZone.resize(water.Particles().size(),2);
                for (std::size_t j=0;j<lastZone.size();++j) {
                    const auto p=water.Particles()[j].position;
                    auto checked=p;
                    const int zone=wall.Local(p).z>=-1.e-9?2:int(wall.Contains(p));
                    if (!wall.Project(checked,water.ContactRadius()) ||
                        (checked-p).SquaredLength()>1.e-18 || zone+lastZone[j]==1) return 9;
                    lastZone[j]=static_cast<unsigned char>(zone);
                }
            }
            reaction+=water.BoundaryImpulse().z;
            stop+=body.Read().supportForce*dt;
            if (frame>30 && !pump.Advance(water,body,dt)) return 6;
        }
        const auto& c=body.Boundary();
        const auto z1=c.World({-.075,0,0}).z,z2=c.World({.075,0,0}).z;
        int fresh=0,ambient=0;
        for (std::size_t i=0;i<water.Particles().size();++i)
            if (c.Contains(water.Particles()[i].position)) ++(i<bathSize?ambient:fresh);
        const double inside=unit*(fresh+ambient);
        if (std::abs(water.Volume()*1.e6-9342-pump.Delivered()*1.e6)>1.e-6) return 7;
        out<<frame/60.<<','<<body.Read().angle/rad<<','<<1000*c.World({0,0,-.09}).z<<','
           <<1000*std::min(z1,z2)<<','<<1000*std::max(z1,z2)<<','<<pump.Delivered()*1.e6<<','
           <<pump.Pending()*1.e6<<','<<unit*fresh<<','<<unit*ambient<<','<<inside<<','
           <<FlotationReserve(g,inside*1.e-6)*1000<<','<<60*reaction<<','<<60*stop<<','
           <<water.Particles().size()<<','<<retries<<'\n';
        if (frame%2==0 || frame==end) slice(view,water,bathSize);
        if (frame%60==0 || frame==end) {
            out.flush();
            std::cout<<file<<" t "<<frame/60.<<" feed "<<pump.Delivered()*1.e6<<" inside "<<inside
                     <<" bath "<<ambient*unit<<" rim "<<z1*1000<<std::endl;
        }
    }
    out.close();view.close();
    return out && view?0:8;
}
