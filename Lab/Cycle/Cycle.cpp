#include "../Free/Tank.h"
#include "FluidJenda/OpenVessel.h"
#include <iomanip>
#include <iostream>
#include <string>

using namespace Basin;
int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    const std::string restart=argc==7?argv[6]:"keep";
    if (restart!="keep" && restart!="zero" && restart!="reset") return 2;
    const int mm=std::stoi(argv[2]),turn=std::stoi(argv[3]),leg=std::stoi(argv[4]);
    const std::string mode=argv[5];
    if ((turn!=40 && turn!=50 && turn!=60) || (leg!=12 && leg!=36) ||
        (mode!="kernel" && mode!="half" && mode!="contact")) return 2;
    const auto outside=mode=="kernel"?OpenVessel::Exterior::Kernel:
                       mode=="half"?OpenVessel::Exterior::HalfKernel:OpenVessel::Exterior::Contact;
    ParticleLiquid water;
    if (!bath(water,mm,true)) return 3;
    const VesselGeometry g{.12,.075,.015,.015,1.6};
    OpenVessel cup;
    // Identical 0.6 s prelude. The two legs are time-reversed smooth steps.
    const int back=48+2*leg;
    const auto height=[&](double frame) {
        const auto smooth=[](double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);};
        if (frame<36) return .06-.01*smooth(frame/24);
        return .05+.001*(turn-50)*smooth(std::min(frame-36,back-frame)/leg);
    };
    std::ofstream out(argv[1]),view(std::string(argv[1])+".bin",std::ios::binary);
    out<<"time_s,base_mm,velocity_mm_s,force_N,density_N,contact_N,reference_N,inside_ml,below_ml,core_ml,volume_ml,rms_mm_s,top_mm,retries\n"<<std::setprecision(12);
    double sum=0,offset=0;
    for (int frame=0;frame<=back+144;++frame) {
        double total=0,support=0;
        int retries=0;
        if (!frame && !cup.Set(g,{.165,.135,.15},0,OpenVessel::Rim::Flush,outside)) return 4;
        // Change only velocities at the first return to 50 mm. The "reset"
        // control passes through the same restart with the velocities intact.
        if (frame==back+1 && restart!="keep") {
            auto particles=water.Particles();
            if (restart=="zero") for (auto& p:particles) p.velocity={};
            ParticleSettings s;
            s.spacing=.001*mm;s.upper={.33,.27,.36};
            s.mirrorWalls=true;s.smoothingHz=480;
            offset=water.Time();
            if (!water.Reset(s,std::move(particles))) return 8;
        }
        const double time=frame/60.-offset;
        while (time-water.Time()>1.e-12) {
            double dt=std::min(1./480,time-water.Time());
            for (;;) {
                const double base=height((offset+water.Time()+dt)*60);
                if (!cup.Set(g,{.165,.135,base+g.Height()},0,OpenVessel::Rim::Flush,outside)) return 4;
                if (water.Step(dt,&cup)) break;
                if ((dt*=.5)<1.e-6) return 5;
                ++retries;
            }
            total+=water.BoundaryImpulse().z;
            support+=water.BoundaryDensityImpulse().z;
        }
        int inside=0,below=0,core=0;
        double speed2=0,top=0;
        for (const auto& a:water.Particles()) {
            const auto p=cup.Local(a.position);
            if (cup.Contains(a.position)) ++inside;
            if (std::abs(p.x)<.075 && std::abs(p.y)<.075 && p.z<=-g.Height()) {
                ++below;
                if (std::abs(p.x)<.045 && std::abs(p.y)<.045) ++core;
            }
            top=std::max(top,a.position.z);
            speed2+=a.velocity.SquaredLength();
        }
        const double base=height(frame),speed=frame?60000*(base-height(frame-1)):0.;
        const double draft=(water.Volume()-.33*.27*base)/(.33*.27-g.Area());
        if (draft<0 || draft>=g.Height() || inside) return 6;
        if (frame%2==0) slice(view,water,water.Particles().size());
        const double reference=water.Material().SpecificWeightNPerM3()*g.Area()*draft;
        const double unit=water.Volume()*1.e6/water.Particles().size();
        if (frame>back+126) sum+=total/.30;
        out<<frame/60.<<','<<1000*base<<','<<speed<<','<<60*total<<','<<60*support
           <<','<<60*(total-support)<<','<<reference<<','<<unit*inside<<','<<unit*below
           <<','<<unit*core<<','<<water.Volume()*1.e6<<','<<1000*std::sqrt(speed2/water.Particles().size())
           <<','<<top*1000<<','<<retries<<'\n';
        if (frame==back+144) std::cout<<argv[1]<<" mean "<<sum<<" below "<<below*unit<<std::endl;
    }
    out.close();view.close();
    return out && view?0:7;
}
