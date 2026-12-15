#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {
using namespace FluidJenda;
constexpr double Pi=3.141592653589793, Length=1.2, Width=.15, Depth=.2, G=9.81;
constexpr double Speed=.14;
constexpr int Hz=120;

// First and second standing modes in a rectangular tank with free slip.
// The initially flat surface has its maximum modal velocity at t=0.
struct Mode {
    double k,omega,period;
    explicit Mode(int number):k(number*Pi/Length),omega(std::sqrt(G*k*std::tanh(k*Depth))),
                              period(2*Pi/omega) {}
    Point3 Field(Point3 p) const {
        return {std::sin(k*p.x)*std::cosh(k*p.z)/std::cosh(k*Depth),0,
                -std::cos(k*p.x)*std::sinh(k*p.z)/std::cosh(k*Depth)};
    }
};

struct Result {
    double period=0, amplitude=0, rms=0, kinetic=0;
};
bool run(int resolution,int number,bool mirror,Result& result,std::ostream* trace)
{
    const Mode mode(number);
    ParticleSettings s;
    s.spacing=1./resolution;
    s.upper={Length,Width,.4};
    s.mirrorWalls=mirror;
    const auto count=[&](double l){return static_cast<int>(std::lround(l*resolution));};
    std::vector<LiquidParticle> samples;
    double norm=0;
    for (int i=0;i<count(Length);++i)
    for (int j=0;j<count(Width);++j)
    for (int k=0;k<count(Depth);++k) {
        const Point3 p{(i+.5)*s.spacing,(j+.5)*s.spacing,(k+.5)*s.spacing};
        const auto v=mode.Field(p);
        samples.push_back({p,v*Speed});
        norm+=v.SquaredLength();
    }
    ParticleLiquid liquid;
    if (!liquid.Reset(s,std::move(samples))) return false;
    const int steps=static_cast<int>(std::ceil(1.45*Hz*mode.period));
    const auto atT=static_cast<int>(std::lround(mode.period*Hz));
    double previous=0, first=-1;
    for (int i=0;i<=steps;++i) {
        if (i && !liquid.Step(1./Hz)) return false;
        const double time=liquid.Time();
        double v=0,kinetic=0;
        for (const auto& a:liquid.Particles()) {
            const auto field=mode.Field(a.position);
            v+=field.x*a.velocity.x+field.z*a.velocity.z;
            kinetic+=a.velocity.SquaredLength();
        }
        v/=norm*Speed;
        kinetic/=norm*Speed*Speed;
        const double ref=std::cos(time*mode.omega);
        if (!std::isfinite(v) || !std::isfinite(kinetic)) return false;
        if (i<=atT) result.rms+=(v-ref)*(v-ref);
        if (i==atT) {result.amplitude=v;result.kinetic=kinetic;}
        if (previous>0 && v<=0) {
            const double zero=(i-1+previous/(previous-v))/Hz;
            if (first<0) first=zero;
            else if (!result.period && zero-first>.5*mode.period) result.period=zero-first;
        }
        if (trace) *trace<<resolution<<','<<number<<','<<mirror<<','<<time<<','<<ref<<','<<v<<','<<kinetic<<'\n';
        previous=v;
    }
    result.rms=std::sqrt(result.rms/(atT+1));
    return std::abs(liquid.Volume()-Length*Width*Depth)<1.e-12;
}

bool compare(int resolution,int number,std::ostream* summary,std::ostream* trace)
{
    Result old,wall;
    const Mode m(number);
    for (bool mirror:{false,true}) {
        auto& r=mirror?wall:old;
        if (!run(resolution,number,mirror,r,trace)) return false;
        std::cout<<resolution<<" mode "<<number<<" mirror "<<mirror<<" T "<<r.period<<" / "
                 <<m.period<<" amplitude "<<r.amplitude<<" RMS "<<r.rms<<" K "<<r.kinetic<<'\n';
        if (summary) {
            *summary<<resolution<<','<<number<<','<<mirror<<','<<m.period<<','<<m.omega/m.k<<',';
            if (r.period>0) *summary<<r.period<<','<<2*Pi/(m.k*r.period);
            else *summary<<',';
            *summary<<','<<r.amplitude<<','<<r.rms<<','<<r.kinetic<<'\n';
        }
    }
    return wall.period>0 && std::abs(wall.period/m.period-1)<.12 && wall.rms<old.rms &&
           wall.amplitude>old.amplitude && wall.amplitude>.35 && wall.kinetic<1;
}
}
int main(int argc,char** argv)
{
    if (argc==1) return compare(20,1,nullptr,nullptr)?0:1;
    if (argc!=2) return 2;
    const std::filesystem::path root(argv[1]);
    std::filesystem::create_directories(root);
    std::ofstream summary(root/"flume.csv"),trace(root/"trace.csv");
    summary<<std::setprecision(10)
           <<"samples_per_m,mode,mirror,ideal_s,ideal_m_s,measured_s,measured_m_s,modal_T,rms,kinetic_T\n";
    trace<<std::setprecision(10)
         <<"samples_per_m,mode,mirror,time_s,ideal,modal,kinetic_ratio\n";
    bool ok=true;
    for (int resolution:{20,40}) for (int mode:{1,2}) {
        if (!compare(resolution,mode,&summary,&trace)) ok=false;
    }
    summary.close();trace.close();
    return ok && summary && trace ? 0:1;
}
