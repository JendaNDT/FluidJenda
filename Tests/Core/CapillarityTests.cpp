#include "FluidJenda/Particles.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
constexpr double pi=3.141592653589793,d=.001,dt=.0001;
void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double a,double b,double tolerance=1.e-11)
{
    if (!(std::abs(a-b)<=tolerance)) {std::cerr<<a<<" expected "<<b<<'\n';std::exit(1);}
}
ParticleSettings config()
{
    ParticleSettings s;
    s.capillarity={.072,false,90};
    s.spacing=d;s.gravity={};s.smoothing=0;s.upper={.03,.03,.03};
    return s;
}
void laplace()
{
    SphericalCap cap;
    const double v=2*pi*d*d*d/3;
    check(EquilibriumCap(v,{.072,true,90},cap),"hemisphere");
    near(cap.height,d);near(cap.baseRadius,d);near(cap.curvatureRadius,d);
    near(cap.pressurePa,144.);
    double previous=1.;
    for (double angle:{10.,40.,75.,90.,115.,160.}) {
        check(EquilibriumCap(v,{.072,true,angle},cap),"reference");
        check(cap.baseRadius<previous,"wetting order");
        previous=cap.baseRadius;
        near(cap.Volume()/v,1.);
        near(std::atan2(cap.height,cap.baseRadius)*360/pi,angle);
        const auto first=cap;
        check(EquilibriumCap(8*v,{.072,true,angle},cap),"scaling");
        near(cap.pressurePa/first.pressurePa,.5);
    }
    const double last=cap.height;
    check(!EquilibriumCap(0,{.072,true,90},cap) && !EquilibriumCap(v,{.072,true,180},cap),"invalid");
    near(cap.height,last,0);
}
double pairSpeed(ParticleSettings s,double distance)
{
    const Point3 p{.01,.01,.01},q=p+Point3{distance*d,0,0};
    ParticleLiquid a;
    check(a.Reset(s,{{p,{}},{q,{}}}) && a.Step(dt),"pair");
    const auto v=a.Particles()[0].velocity,w=a.Particles()[1].velocity;
    near((v+w).SquaredLength(),0,1.e-22);near(v.y,0);near(v.z,0);
    near(a.Volume(),2*d*d*d,1.e-22);
    return v.x;
}
void pair()
{
    auto s=config();
    const double v=pairSpeed(s,1.3);
    check(v>0,"attraction");
    const double h=ParticleLiquid::Support;
    near(v,48/(pi*h*h*h*h)*.072*dt/(1000*d*d)*4/(h*h)*1.3*(1-1.3*1.3/(h*h)));
    near(pairSpeed(s,1.9),0);
    s.capillarity.tensionNm*=.5;
    near(pairSpeed(s,1.3),v*.5);
    s.material=FluidMaterial::Oil();
    near(pairSpeed(s,1.3),v*.5/ .9);
    s.capillarity.tensionNm=0;
    near(pairSpeed(s,1.3),0);
}
void floorForce()
{
    auto s=config();
    s.lower.z=.003;
    const auto drop=[&](double angle,double z,bool wet) {
        s.capillarity={.072,wet,angle};
        ParticleLiquid a;
        check(a.Reset(s,{{{.01,.01,s.lower.z+z*d},{}}}) && a.Step(dt),"wall");
        const auto v=a.Particles()[0].velocity;
        near(v.x,0);near(v.y,0);
        return -v.z;
    };
    const double neutral=drop(90,1,true);
    check(neutral>0,"adhesion");
    near(drop(60,1,true),neutral*1.5);
    near(drop(120,1,true),neutral*.5);
    near(drop(60,1,false),0);
    near(drop(60,2,true),0);
    check(drop(60,.48,true)<1.e-11,"no penetration");
}
void guards()
{
    auto s=config();
    ParticleLiquid a;
    check(a.Reset(s,{{{.01,.01,.01},{}}}) && a.Step(dt),"state");
    const double limit=s.capillarity.StepLimit(d,s.material);
    near(s.capillarity.StepLimit(d*.25,s.material),limit/8);
    check(!a.Step(1.01*limit),"step bound");
    const double inf=std::numeric_limits<double>::infinity(),nan=std::numeric_limits<double>::quiet_NaN();
    for (double bad:{-1.,inf,nan}) {
        s.capillarity={bad,true,90};
        check(!a.Prepare(s),"invalid tension");
    }
    for (double bad:{0.,180.,nan,inf}) {
        s.capillarity={.072,true,bad};
        check(!a.Prepare(s),"invalid angle");
    }
    near(a.Time(),dt,0);
    check(a.Particles().size()==1 && a.Step(limit),"retry");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Laplace") laplace();
    else if (name=="Pair") pair();
    else if (name=="Floor") floorForce();
    else if (name=="Guards") guards();
    else return 2;
}
