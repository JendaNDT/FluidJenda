// Independent all-particle diagnostic. Report the raw particle count even
// when it disagrees with the geometric capacity. Never trim the liquid.
#include "Motion.h"
#include "../Hybrid/Carry.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace FluidJenda;
using namespace Dip;
struct Probe final : ParticleBoundary {
    Carry::Cup cup;
    mutable double correction=0;
    explicit Probe(double rim):cup({Side*.5+.05,Side*.5,rim}) {}
    bool Project(Point3& p,double r) const override {
        const double z=p.z;
        if (!cup.Project(p,r)) return false;
        correction+=p.z-z;
        return true;
    }
};
bool run(const std::filesystem::path& out,int resolution,const Motion& motion,int hz)
{
    if (resolution!=50 && resolution!=100) return false;
    if (!hz) hz=resolution==50?240:480;
    if (hz!=240 && hz!=480) return false;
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
    const int frames=static_cast<int>(std::lround(60*motion.End()));
    const double volume=d*d*d;
    std::ofstream log(out);
    log<<"time_s,rim_m,spacing_m,count,inside_ml,above_rim_ml,wall_reaction_N,in_count,out_count,retries\n"
       <<std::setprecision(12);
    int entered=0,exited=0;
    double previousRim=High;
    std::size_t inside=0;
    for (int frame=0;frame<=frames;++frame) {
        double impulse=0;
        int retries=0;
        const double t=frame/60.;
        while (t-liquid.Time()>1.e-12) {
            double dt=std::min(t-liquid.Time(),1./hz);
            for (;;) {
                const double rim=motion.Rim(liquid.Time()+dt);
                const Probe body(rim);
                if (!liquid.Step(dt,&body)) {
                    ++retries;
                    dt*=.5;
                    if (dt<1.e-6) return false;
                    continue;
                }
                // Equal and opposite of the positional constraint impulse.
                impulse-=body.correction*liquid.Material().DensityKgM3()*volume/dt;
                const Probe old(previousRim);
                for (std::size_t i=0;i<samples.size();++i) {
                    const auto p=liquid.Particles()[i].position;
                    const bool was=old.cup.Contains(samples[i].position), now=body.cup.Contains(p);
                    if (now!=was) {
                        if (now ? samples[i].position.z<previousRim-1.e-10 : p.z<rim-1.e-10)
                            return false; // crossed a wall
                        if (now) ++entered;
                        else ++exited;
                    }
                    samples[i].position=p;
                }
                previousRim=rim;
                break;
            }
        }
        const Probe body(previousRim);
        inside=0;
        int above=0;
        for (const auto& a:liquid.Particles()) {
            if (body.cup.Contains(a.position)) ++inside;
            else if (a.position.z>=previousRim && std::abs(a.position.x-Side/2)<.05 &&
                     std::abs(a.position.y-Side/2)<.05) ++above;
        }
        if (static_cast<int>(inside)!=entered-exited || std::abs(liquid.Volume()-Water*Side*Side)>1.e-12)
            return false;
        log<<t<<','<<previousRim<<','<<d<<','<<samples.size()<<','<<inside*volume*1.e6
           <<','<<above*volume*1.e6<<','<<impulse*60<<','<<entered<<','<<exited<<','<<retries<<'\n';
        if (frame%60==0) { log.flush();std::cout<<t<<" s "<<inside*volume*1.e6<<" ml"<<std::endl; }
    }
    log.close();
    std::cout<<resolution<<" samples/m, final inside "<<inside*volume*1.e6<<" ml"<<std::endl;
    return bool(log);
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && argc!=4) return 2;
    return run(argv[1],std::stoi(argv[2]),Dip::Motion{},argc==4?std::stoi(argv[3]):0)?0:1;
}
