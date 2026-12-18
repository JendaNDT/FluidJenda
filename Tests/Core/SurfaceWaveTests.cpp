#include "FluidJenda/SurfaceWaves.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>

namespace {
using namespace FluidJenda;
constexpr double pi=3.141592653589793;
void check(bool pass,const char* msg) {
    if (!pass) {std::cerr<<msg<<'\n';std::exit(1);}
}
WaveSample at(const SurfaceWaves& w,double x,double y=.1) {
    WaveSample r;
    check(w.Sample(x,y,r),"sample");
    return r;
}
void near(double a,double b,double tol=1.e-12) {
    check(std::abs(a-b)<=tol,"mismatch");
}
WavePool inviscid() {
    WavePool p;
    check(FluidMaterial::TryCustom(4,1000,0,p.fluid),"ideal");
    return p;
}
void dispersion() {
    auto p=inviscid();
    for (int i:{1,10,40}) {
        const double k=i*pi/p.length;
        const double w=std::sqrt((9.81*k+.000072*k*k*k)*std::tanh(k*.05));
        near(SurfaceWaves::Frequency(k,p),w);
        SurfaceWaves field;
        check(field.Reset(p) && field.AddMode(i,0,.0001,0),"mode");
        // Infer phase speed independently from the first sign change.
        double low=0,high=0;
        while (at(field,0).elevation>0 && high<1) {
            low=high;
            const double step=.00001;
            check(field.Advance(step),"phase");
            high+=step;
        }
        check(low<=pi/(2*w) && high>=pi/(2*w),"quarter period");
        near((2*p.length/i)/(4*high),w/k,.003);
    }
    const double k=400;
    const double cap=SurfaceWaves::Frequency(k,p);
    p.tension=0;
    check(cap>1.4*SurfaceWaves::Frequency(k,p),"capillary term");
}
void budget() {
    SurfaceWaves field;
    check(field.Reset(inviscid()) && field.Impact(.113,.081,.013,.00002),"hit");
    const double initial=field.EnergyJ();
    check(initial>0,"energy");
    for (int n=0;n<60;++n) {
        check(field.Advance(.05),"tick");
        near(field.EnergyJ()/initial,1.,2.e-12);
        std::vector<double> z;
        check(field.Heights(96,64,z),"grid");
        near(std::accumulate(z.begin(),z.end(),0.),0.);
        near(z[17+19*96],at(field,.3*17.5/96,.2*19.5/64).elevation);
    }
}
void reflection() {
    WavePool p;
    SurfaceWaves a,b;
    check(a.Reset(p) && a.Impact(.24,.1,.02,.0001),"wall");
    p.length*=2;p.modesX*=2;
    check(b.Reset(p) && b.Impact(.24,.1,.02,.0001) && b.Impact(.36,.1,.02,.0001),"mirror");
    double peak=0;
    for (int n=0;n<70;++n) {
        check(a.Advance(.005) && b.Advance(.005),"time");
        near(at(a,.3).slopeX,0);
        near(at(a,.25).elevation,at(b,.25).elevation);
        peak=std::max(peak,std::abs(at(a,.3).elevation));
    }
    check(peak>1.e-5,"arrival at wall");
}
void interference() {
    SurfaceWaves a,b,c;
    check(a.Reset({}) && b.Reset({}) && c.Reset({}),"reset");
    check(a.Impact(.1,.1,.01,.0001) && b.Impact(.2,.1,.01,.0001) &&
          c.Impact(.1,.1,.01,.0001) && c.Impact(.2,.1,.01,.0001),"hits");
    for (int n=0;n<40;++n) {
        check(a.Advance(.01) && b.Advance(.01) && c.Advance(.01),"time");
        near(at(c,.13).elevation,at(a,.13).elevation+at(b,.13).elevation);
        near(at(c,.15).elevation,2*at(a,.15).elevation);
        near(at(c,.15).slopeX,0.);
    }
}
void decay() {
    double previous=2.;
    for (auto material:{FluidMaterial::Water(),FluidMaterial::Oil(),FluidMaterial::Honey()}) {
        WavePool p;p.fluid=material;p.tension=0;
        SurfaceWaves a;
        check(a.Reset(p) && a.AddMode(10,0,.0006,0),"wave");
        const auto initial=a.EnergyJ();
        auto b=a;
        check(b.Advance(.6),"coarse step");
        for (int i=0;i<60;++i) {
            const double old=a.EnergyJ();
            check(a.Advance(.01) && a.EnergyJ()<=old,"decay");
        }
        near(at(a,0).elevation,at(b,0).elevation);
        const double ratio=a.EnergyJ()/initial;
        check(ratio>0 && ratio<previous,"viscous ordering");
        previous=ratio;
    }
}
void guards() {
    SurfaceWaves w;
    const double bad=std::numeric_limits<double>::quiet_NaN();
    WaveSample s;
    check(!w.Advance(0) && !w.Sample(0,0,s),"empty");
    check(w.Reset({}) && w.Impact(.1,.1,.01,.001),"good");
    const auto energy=w.EnergyJ();
    WavePool p;p.depth=-1;
    check(!w.Reset(p) && !w.Impact(.2,.5,.1,1) && !w.Impact(0,0,0,1) &&
          !w.Impact(.1,.1,.01,bad) && !w.AddMode(0,0,.01,0) && !w.AddMode(-1,0,0,0) &&
          !w.Sample(bad,.1,s) && !w.Advance(-1) && !w.Advance(bad),"invalid input");
    std::vector<double> values;
    check(!w.Heights(2,2,values),"aliasing");
    near(w.EnergyJ(),energy,0);
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    const std::string name=argv[1];
    if (name=="Dispersion") dispersion();
    else if (name=="VolumeEnergy") budget();
    else if (name=="Reflection") reflection();
    else if (name=="Interference") interference();
    else if (name=="Decay") decay();
    else if (name=="Guards") guards();
    else return 2;
}
