#include "Tank.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {
using namespace Spill;
using Rim=OpenVessel::Rim;
constexpr double releaseTime=3.6;
double path(double t,int degrees,int duration)
{
    const double u=std::clamp((t-.4)/duration,0.,1.);
    return degrees*rad*u*u*(3.-2.*u);
}
void word(std::ostream& f,int n)
{
    f.put(static_cast<char>(n&255));
    f.put(static_cast<char>((n>>8)&255));
}
struct Event {double t=-1,angle=-1;};
bool run(const std::string& file,int mm,int hz,int ml,int degrees,Rim rim,bool release,bool record,bool settle,int duration,bool scaled)
{
    if (duration<1 || duration>30 || (release && duration!=3) ||
        (mm!=10 && mm!=5) || (hz!=480 && hz!=960 && hz!=1920) ||
        ml<0 || ml>1200 || ml%100 || degrees<0 || degrees>65) return false;
    const double unit=mm*mm*mm*.001;
    HingeSettings mount;
    mount.edge=rim;
    HingedVessel body;
    if (!body.Start({},mount)) return false;
    ParticleLiquid liquid;
    if (!seed(body.Boundary(),liquid,mm,ml,scaled?480.:0.)) return false;
    auto samples=liquid.Particles();
    std::ofstream log(file),section;
    if (record) section.open(file+".bin",std::ios::binary);
    if (!log || (record && !section)) return false;
    log<<"time_s,angle_deg,omega_rad_s,inside_ml,transit_ml,basin_ml,limit_ml,water_N,"
       <<"water_Nm,gravity_Nm,damping_Nm,drive_Nm,free,entries,exits,retries,first_edge_s,first_edge_deg,"
       <<"first_basin_s,max_balance_Nms\n"<<std::setprecision(12);
    int entered=0,exited=0;
    Event edge,basin;
    const int end=release?420:60*(duration+(settle?5:2));
    double maxError=0;
    for (int frame=0;frame<=end;++frame) {
        double vertical=0,fluid=0,weight=0,damping=0,drive=0;
        const double t=frame/60.;
        int retries=0;
        while (t-liquid.Time()>1.e-12) {
            double dt=std::min(t-liquid.Time(),1./hz);
            const auto prior=body.Boundary();
            const auto prev=body.Read();
            const bool free=release && liquid.Time()>=releaseTime-1.e-12;
            while (!(free?body.Release(liquid,dt):body.Drive(liquid,dt,path(liquid.Time()+dt,degrees,duration)))) {
                dt*=.5;
                ++retries;
                if (dt<1.e-6) {std::cerr<<"Step failed at "<<liquid.Time()<<'\n';return false;}
            }
            const auto& r=body.Read();
            const auto& current=body.Boundary();
            const double error=body.Inertia()*(r.speed-prev.speed)-
                dt*(r.waterTorque+r.weightTorque+r.bearingTorque+r.driveTorque);
            if (!(std::abs(error)<1.e-10 && std::abs(r.speed)<100)) return false;
            maxError=std::max(maxError,std::abs(error));
            vertical+=liquid.BoundaryImpulse().z;
            fluid+=r.waterTorque*dt;
            weight+=r.weightTorque*dt;
            damping+=r.bearingTorque*dt;
            drive+=r.driveTorque*dt;
            for (std::size_t i=0;i<samples.size();++i) {
                const auto p=liquid.Particles()[i].position;
                const auto q=current.Local(p),a=prior.Local(samples[i].position);
                const bool now=inCup(q),was=inCup(a);
                if (now!=was) {
                    const auto above=now?a:q;
                    if (above.z< -1.e-10) {
                        std::cerr<<"Side crossing "<<liquid.Time()<<" from "<<a.x<<','<<a.y<<','<<a.z
                                 <<" to "<<q.x<<','<<q.y<<','<<q.z<<'\n';
                        return false;
                    }
                    if (now) ++entered;
                    else ++exited;
                }
                samples[i].position=p;
                if (edge.t<0 && (std::abs(q.x)>.058 || std::abs(q.y)>.058))
                    edge={liquid.Time(),r.angle/rad};
                if (basin.t<0 && p.z<=liquid.ContactRadius()+1.e-9)
                    basin={liquid.Time(),r.angle/rad};
            }
        }
        int inside=0,low=0;
        for (const auto& a:liquid.Particles()) {
            const auto p=a.position;
            const auto q=body.Boundary().Local(p);
            const bool in=inCup(q);
            if (in) ++inside;
            if (p.z<.05) ++low;
            if (record && frame%2==0 && std::abs(q.y)<.015001) {
                word(section,int(std::lround(10000*p.x))|(in?16384:p.z>=.05?8192:0));
                word(section,int(std::lround(10000*p.z)));
                section.put(static_cast<char>(std::lround((q.y+.015)*8000)));
            }
        }
        if (record && frame%2==0) word(section,65535);
        if (inside!=int(samples.size())+entered-exited || std::abs(liquid.Volume()*1.e6-ml)>1.e-6)
            return false;
        const auto& r=body.Read();
        log<<t<<','<<r.angle/rad<<','<<r.speed<<','<<inside*unit<<','<<ml-(inside+low)*unit
           <<','<<low*unit<<','<<body.Boundary().RetentionLimit()*1.e6<<','<<vertical*60
           <<','<<fluid*60<<','<<weight*60<<','<<damping*60<<','<<drive*60<<','<<r.released
           <<','<<entered<<','<<exited<<','<<retries<<','<<edge.t<<','<<edge.angle
           <<','<<basin.t<<','<<maxError<<'\n';
        if (frame%60==0) {
            log.flush();
            std::cout<<file<<' '<<t<<" s "<<r.angle/rad<<" deg "<<inside*unit<<" ml, edge "
                     <<edge.angle<<" deg"<<std::endl;
        }
    }
    log.close();
    if (record) section.close();
    return log && (!record || section);
}
}
int main(int argc,char** argv)
{
    if (argc<8 || argc>10) return 2;
    const bool record=std::string(argv[argc-1])=="slice";
    const int count=argc-int(record);
    if (count<8 || count>9) return 2;
    int duration=3;
    if (count==9) {
        const std::string option=argv[8];
        if (option.size()>2 || option.find_first_not_of("0123456789")!=std::string::npos ||
            option.empty()) return 2;
        duration=std::stoi(option);
    }
    const std::string edge=argv[6],mode=argv[7];
    if ((edge!="sphere" && edge!="flush" && edge!="pressure" && edge!="flush-scaled") ||
        (mode!="drive" && mode!="free" && mode!="settle")) return 2;
    const auto model=edge=="sphere"?Rim::Sphere:edge=="pressure"?Rim::FlushPressure:Rim::Flush;
    return run(argv[1],std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),
               std::stoi(argv[5]),model,mode=="free",record,mode=="settle",duration,edge=="flush-scaled")?0:1;
}
