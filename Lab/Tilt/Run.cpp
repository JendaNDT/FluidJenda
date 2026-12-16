// Reproduce the v24 trajectory with a freely flowing 3D tank. No cap,
// particle creation or deletion. Every change of region must cross the mouth.
#include "FluidJenda/OpenVessel.h"
#include "../Immersion/Motion.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace FluidJenda;
using namespace Dip;
constexpr double radians=3.141592653589793/180.;

struct Pose : ParticleBoundary {
    OpenVessel cup;
    bool support;
    double pitch,rim,cx;
    Pose(double t,double tilt,bool walls):support(walls) {
        const Motion path;
        double u=std::clamp((t-Start)/path.travel,0.,1.);
        pitch=tilt*u*u*u*(10.+u*(-15.+6.*u));
        rim=path.Rim(t);
        cx=.5*Side+.5*VesselGeometry{}.Height()*std::sin(pitch*radians);
        cup.Set({}, {cx,.5*Side,rim},pitch*radians);
    }
    bool Project(Point3& p,double r) const override { return cup.Project(p,r); }
    WallSample SupportAt(Point3 p,double d) const override {
        return support?cup.SupportAt(p,d):WallSample{};
    }
};

bool crossesOpening(Point3 a,Point3 b)
{
    if (a.z<0 || b.z>=0) return false;
    const auto at=a+(b-a)*(a.z/(a.z-b.z));
    return std::abs(at.x)<=.05 && std::abs(at.y)<=.05;
}

// Little-endian coordinates in tenths of a mm for a 30 mm central slice.
// Y is used for depth order. Flags and amounts use unrounded positions.
void word(std::ostream& log,int value)
{
    log.put(static_cast<char>(value&255));
    log.put(static_cast<char>((value>>8)&255));
}
bool run(const std::filesystem::path& out,int resolution,int hz,int tilt,bool support,bool record,bool settle)
{
    if ((resolution!=50 && resolution!=100) || (hz!=240 && hz!=480 && hz!=960) ||
        tilt< -45 || tilt>45) return false;
    ParticleSettings s;
    const double d=1./resolution;
    s.spacing=d;
    s.upper={Side,Side,.64};
    s.mirrorWalls=true;
    std::vector<LiquidParticle> samples;
    for (int k=0;k<resolution/5;++k)
    for (int j=0;j<resolution*8/25;++j)
    for (int i=0;i<resolution*8/25;++i)
        samples.push_back({{(i+.5)*d,(j+.5)*d,(k+.5)*d},{}});
    ParticleLiquid liquid;
    if (!liquid.Reset(s,samples)) return false;
    const int frames=static_cast<int>(std::lround(60*Motion{}.End())+(settle?240:0));
    const double volume=d*d*d;
    std::ofstream log(out);
    std::ofstream slice;
    if (record) slice.open(out.string()+".bin",std::ios::binary);
    if (!log || (record && !slice)) return false;
    log<<"time_s,rim_m,angle_deg,centre_x_m,spacing_mm,hz,pressure_wall,count,inside_ml,"
       <<"above_rim_ml,wall_reaction_N,in_count,out_count,retries\n"<<std::setprecision(12);
    int entered=0,exited=0;
    Pose old(0,tilt,support);
    for (int frame=0;frame<=frames;++frame) {
        double impulse=0;
        int retries=0;
        const double t=frame/60.;
        while (t-liquid.Time()>1.e-12) {
            double dt=std::min(t-liquid.Time(),1./hz);
            for (;;) {
                const Pose body(liquid.Time()+dt,tilt,support);
                if (!liquid.Step(dt,&body)) {
                    ++retries;
                    dt*=.5;
                    if (dt<1.e-6) {std::cerr<<"Step failed at "<<liquid.Time()<<" s\n";return false;}
                    continue;
                }
                impulse+=liquid.BoundaryImpulse().z;
                for (std::size_t i=0;i<samples.size();++i) {
                    const auto p=liquid.Particles()[i].position;
                    const auto last=samples[i].position;
                    const bool was=old.cup.Contains(last), now=body.cup.Contains(p);
                    if (now!=was) {
                        const auto a=old.cup.Local(last), b=body.cup.Local(p);
                        if (!(now?crossesOpening(a,b):crossesOpening(b,a))) {
                            std::cerr<<"Wall crossing at "<<liquid.Time()<<" particle "<<i<<'\n';
                            return false;
                        }
                        if (now) ++entered;
                        else ++exited;
                    }
                    samples[i].position=p;
                }
                old=body;
                break;
            }
        }
        int inside=0,above=0;
        for (const auto& a:liquid.Particles()) {
            const auto p=a.position;
            const auto q=old.cup.Local(p);
            const bool in=old.cup.Contains(p);
            const bool over=q.z>=0 && std::abs(q.x)<=.05 && std::abs(q.y)<=.05;
            if (in) ++inside;
            if (over) ++above;
            if (record && frame%2==0 && std::abs(q.y)<=.015) {
                word(slice,int(std::lround(p.x*10000))|(in?16384:over?8192:0));
                word(slice,int(std::lround(p.z*10000)));
                slice.put(static_cast<char>(std::lround((q.y+.015)*8000)));
            }
        }
        if (record && frame%2==0) word(slice,65535);
        if (inside!=entered-exited || std::abs(liquid.Volume()-Water*Side*Side)>1.e-12)
            return false;
        log<<t<<','<<old.rim<<','<<old.pitch<<','<<old.cx<<','<<d*1000<<','<<hz<<','
           <<support<<','<<samples.size()<<','<<inside*volume*1.e6<<','<<above*volume*1.e6<<','
           <<impulse*60<<','<<entered<<','<<exited<<','<<retries<<'\n';
        if (frame%60==0 || frame==frames) {
            log.flush();
            std::cout<<out.filename()<<' '<<t<<" s "<<inside*volume*1.e6<<" ml"<<std::endl;
        }
    }
    log.close();
    if (record) slice.close();
    return log && (!record || slice);
}
}
int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    const std::string mode(argv[5]);
    const std::string output=argc==7?argv[6]:"";
    if ((mode!="contact" && mode!="pressure") ||
        (!output.empty() && output!="slice" && output!="settle")) return 2;
    return run(argv[1],std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),
               mode=="pressure",output=="slice",output=="settle")?0:1;
}
