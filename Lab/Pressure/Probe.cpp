#include "../Free/Tank.h"
#include "FluidJenda/OpenVessel.h"
#include <iomanip>
#include <iostream>
#include <string>

using namespace Basin;
int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    const int mm=std::stoi(argv[2]),target=std::stoi(argv[3]),shift=std::stoi(argv[4]);
    const std::string mode=argv[5];
    const bool squeeze=target==mm;
    if ((!squeeze && (target<40 || target>60)) || shift<0 || shift>1 ||
        (mode!="kernel" && mode!="contact" && mode!="half")) return 2;
    const auto outside=mode=="kernel"?OpenVessel::Exterior::Kernel:
                       mode=="half"?OpenVessel::Exterior::HalfKernel:OpenVessel::Exterior::Contact;
    ParticleLiquid water;
    if (!bath(water,mm,true)) return 3;
    const VesselGeometry g{.12,.075,.015,.015,1.6};
    OpenVessel cup;
    std::ofstream out(argv[1]);
    std::ofstream view;
    if (squeeze) view.open(std::string(argv[1])+".bin",std::ios::binary);
    out<<"time_s,base_mm,shift_mm,force_N,density_N,contact_N,reference_N,inside_ml,below_ml,volume_ml,rms_m_s,retries\n"<<std::setprecision(12);
    double mean=0;
    const int end=squeeze?90:60;
    for (int frame=0;frame<=end;++frame) {
        double total=0,support=0,base=.06,offset=0;
        int retries=0;
        if (!frame && !cup.Set(g,{.165,.135,.15},0,OpenVessel::Rim::Flush,outside)) return 4;
        while (frame/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,frame/60.-water.Time());
            for (;;) {
                const double r=std::min(1.,(water.Time()+dt)/(squeeze?1.:.4));
                const double fraction=r*r*(3.-2.*r);
                base=.06+(.001*target-.06)*fraction;
                offset=.5*shift*water.Spacing()*fraction;
                if (!cup.Set(g,{.165+offset,.135,base+g.Height()},0,OpenVessel::Rim::Flush,outside)) return 4;
                if (water.Step(dt,&cup)) break;
                if ((dt*=.5)<1.e-6) return 5;
                ++retries;
            }
            total+=water.BoundaryImpulse().z;
            support+=water.BoundaryDensityImpulse().z;
        }
        int inside=0,below=0;
        double speed2=0;
        for (const auto& a:water.Particles()) {
            const auto p=cup.Local(a.position);
            if (cup.Contains(a.position)) ++inside;
            if (std::abs(p.x)<.075 && std::abs(p.y)<.075 && p.z<=-g.Height()) ++below;
            speed2+=a.velocity.SquaredLength();
        }
        // Closed tank. Volume outside the shell = A * base + (A - B) * draft.
        const double draft=(water.Volume()-.33*.27*base)/(.33*.27-g.Area());
        if (!squeeze && (draft<0 || draft>=g.Height() || inside)) return 6;
        // The dry-cavity reference is not applicable during submerged drainage.
        if (squeeze && frame%2==0) slice(view,water,water.Particles().size());
        const double reference=squeeze?0:water.Material().SpecificWeightNPerM3()*g.Area()*draft;
        const double unit=water.Volume()*1.e6/water.Particles().size();
        if (frame>end-18) mean+=total/.30;
        out<<frame/60.<<','<<1000*base<<','<<1000*offset<<','<<60*total<<','<<60*support
           <<','<<60*(total-support)<<','<<reference<<','<<unit*inside<<','<<unit*below
           <<','<<water.Volume()*1.e6<<','<<std::sqrt(speed2/water.Particles().size())<<','<<retries<<'\n';
        if (frame==end) std::cout<<argv[1]<<" mean "<<mean<<" below "<<below*unit<<std::endl;
    }
    out.close();
    if (squeeze) {view.close();if (!view) return 7;}
    return out?0:7;
}
