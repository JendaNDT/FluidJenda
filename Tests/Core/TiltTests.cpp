#include "FluidJenda/OpenVessel.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
constexpr double pi=3.141592653589793;
void check(bool pass,const char* message)
{
    if (!pass) { std::cerr<<message<<'\n'; std::exit(1); }
}
void near(double a,double b,double tolerance=1.e-12)
{
    if (!(std::abs(a-b)<=tolerance)) {
        std::cerr<<a<<" != "<<b<<" tolerance "<<tolerance<<'\n';
        std::exit(1);
    }
}
void same(Point3 a,Point3 b,double tolerance=1.e-12)
{
    near(a.x,b.x,tolerance);near(a.y,b.y,tolerance);near(a.z,b.z,tolerance);
}
void geometry()
{
    OpenVessel cup;
    const VesselGeometry shape;
    const Point3 centre{.32,.34,.33},q{.025,-.03,-.01};
    for (double phi:{0.,pi/6,-pi/4,pi*.42,pi/2,pi}) {
        check(cup.Set(shape,centre,phi),"pose");
        same(cup.Local(cup.World(q)),q);
        check(cup.Contains(cup.World(q)) && !cup.Contains(cup.World({0,0,.001})),"cavity");
        near(cup.VolumeBelow(centre.z-.5*shape.depth*std::cos(phi)),.00065);
        near(cup.VolumeBelow(centre.z-.05*std::abs(std::sin(phi))),cup.RetentionLimit());
        near(cup.VolumeBelow(-1),0.);
        near(cup.VolumeBelow(1),.0013);
        double previous=0;
        for (int i=0;i<101;++i) {
            const double level=cup.VolumeBelow(.01*i);
            check(level>=previous && level<=shape.Capacity(),"monotone solid cut");
            previous=level;
        }
    }
    check(cup.Set(shape,centre,pi/4),"45 degrees");
    near(cup.RetentionLimit(),.0008);
    check(cup.Set(shape,centre,std::atan(2.)),"triangular cut");
    near(cup.RetentionLimit(),.0004225);
    VesselGeometry bad;
    bad.base=0;
    check(!cup.Set(bad,centre,0) && !cup.Set({},centre,NAN),"invalid pose");
    near(cup.RetentionLimit(),.0004225);
}
void displacement()
{
    const VesselGeometry g{.12,.075,.015,.015,1.6};
    OpenVessel cup;
    constexpr Point3 rim{.165,.135,.15};
    check(cup.Set(g,rim,0),"level pose");
    near(cup.EnvelopeBelow(.06),0);
    near(cup.EnvelopeBelow(.12),.00135);
    near(cup.EnvelopeBelow(.15),.002025);
    near(cup.EnvelopeBelow(.15)-cup.VolumeBelow(.15),.000945);
    // Initial displaced volume inferred independently from the level rise.
    near(.33*.27*.12-.009342,cup.EnvelopeBelow(.12));
    for (double phi:{0.,.03,-.03,pi/6,-pi/4,pi/2,pi*.76,pi}) {
        check(cup.Set(g,rim,phi),"tilted envelope");
        const double centre=rim.z-.5*g.Height()*std::cos(phi);
        near(cup.EnvelopeBelow(centre),.002025/2);
        double previous=0;
        for (int i=0;i<361;++i) {
            const double level=i*.001;
            near(cup.EnvelopeBelow(level)+cup.EnvelopeBelow(2*centre-level),.002025);
            const double shell=cup.EnvelopeBelow(level)-cup.VolumeBelow(level);
            check(shell>=previous-1.e-12 && shell<=.000945+1.e-12,"solid volume");
            previous=shell;
        }
        near(previous,.000945);
    }
}
void contact()
{
    OpenVessel cup;
    check(cup.Set({},{.22,.16,.17},pi/6),"pose");
    constexpr double r=.0096;
    auto project=[&](Point3 local){
        auto p=cup.World(local);
        check(cup.Project(p,r),"project");
        const auto once=p;
        check(cup.Project(p,r),"second contact");
        same(p,once);
        return cup.Local(p);
    };
    same(project({.049,0,-.04}),{.05-r,0,-.04});
    same(project({0,0,-.129}),{0,0,-.13+r});
    same(project({.059,0,-.05}),{.058+r,0,-.05});
    same(project({.052,0,.008}),{.052,0,r});
    same(project({0,0,.001}),{0,0,.001});
    const auto offset=project({.061,0,-.142})-Point3{.058,0,-.138};
    same(offset,{.6*r,0,-.8*r});
    // A point outside the rounded corner may lie inside its bounding box.
    // Avoid even an ulp of motion when the domain floor already holds it.
    check(cup.Set({},{.1945,.16,.17},pi/6),"low position");
    const Point3 untouched{.1784,.092797,r};
    auto p=untouched;
    check(cup.Project(p,r),"clear corner");
    same(p,untouched,0.);
    check(!cup.Project(p,.051),"no space for a centre");
}
void pressure()
{
    OpenVessel cup;
    check(cup.Set({},{.2,.2,.3},pi/5),"rotated vessel");
    constexpr double d=.01,eps=1.e-6;
    for (Point3 q: {Point3{.044,0,-.06},Point3{-.044,.042,-.124},Point3{.064,0,-.05},
                    Point3{0,0,-.144},Point3{.045,0,.006}}) {
        const auto p=cup.World(q);
        const auto w=cup.SupportAt(p,d);
        check(w.density>0 && w.push.SquaredLength()>0,"nonempty density");
        for (Point3 axis:{Point3{1,0,0},Point3{0,1,0},Point3{0,0,1}}) {
            const auto dv=axis*(eps*d);
            const auto negative=(cup.SupportAt(p-dv,d).density-cup.SupportAt(p+dv,d).density)/(2*eps);
            near(negative,axis.x*w.push.x+axis.y*w.push.y+axis.z*w.push.z,1.e-7);
        }
    }
    near(cup.SupportAt(cup.World({0,0,-.07}),d).density,0);
    near(cup.SupportAt(cup.World({0,0,.001}),d).density,0);
    VesselGeometry narrow;
    narrow.width=.024;
    check(cup.Set(narrow,{0,0,0},0),"two opposite walls");
    const auto sample=cup.SupportAt({0,0,-.06},d);
    check(sample.density>0,"narrow wall support");
    same(sample.push,{});
}
struct Invalid final : ParticleBoundary {
    bool Project(Point3&,double) const override { return true; }
    WallSample SupportAt(Point3,double) const override { return {NAN,{}}; }
};
void reaction()
{
    OpenVessel cup;
    ParticleSettings s;
    s.spacing=.01;
    s.gravity={0,0,0};
    s.iterations=1;
    const double dt=.002;
    const Point3 centre{.2,.2,.3};
    check(cup.Set({},centre,pi/6),"pose");
    // All centres clear the solid. Only the pressure term can transfer
    // momentum to the vessel on this single iteration.
    std::vector<LiquidParticle> cloud;
    for (int i=0;i<3;++i)
    for (int j=-1;j<=1;++j)
    for (int k=-1;k<=1;++k)
        cloud.push_back({cup.World({.045-i*.01,j*.01,-.06+k*.01}),{}});
    ParticleLiquid liquid;
    check(liquid.Reset(s,cloud) && liquid.Step(dt,&cup),"pressure step");
    Point3 sum;
    for (auto a:liquid.Particles()) sum=sum+a.velocity*.001;
    const auto impulse=liquid.BoundaryImpulse();
    check(impulse.x>0 && impulse.z<0,"reaction direction");
    same(impulse+sum,{});
    const auto position=liquid.Particles()[0].position;
    const Invalid bad;
    check(!liquid.Step(dt,&bad),"reject invalid support");
    same(liquid.BoundaryImpulse(),impulse);
    same(liquid.Particles()[0].position,position);
    near(liquid.Time(),dt);
    check(liquid.Step(dt),"free step");
    same(liquid.BoundaryImpulse(),{});
    // A single centre on the floor transmits only contact impulse.
    check(cup.Set({},centre,0),"level pose");
    s.gravity.z=-9.81;
    check(liquid.Reset(s,{{{.2,.2,.17+.0048},{}}}) && liquid.Step(dt,&cup),"rest");
    near(liquid.BoundaryImpulse().z,-.001*9.81*dt);
}
void scoop()
{
    // Lower an inclined opening through a freely falling sheet, then tip
    // further and let the retained water drain back into the domain.
    OpenVessel cup;
    ParticleSettings s;
    s.spacing=.01;
    s.upper={.4,.4,.5};
    std::vector<LiquidParticle> cloud;
    for (int i=-2;i<=2;++i)
    for (int j=-2;j<=2;++j)
    for (int k=0;k<4;++k)
        cloud.push_back({{.20+.01*i,.20+.01*j,.329+.01*k},{}});
    ParticleLiquid liquid;
    check(liquid.Reset(s,cloud),"sheet");
    int count=0,peak=0;
    for (int k=1;k<=900;++k) {
        const double turn=std::clamp((k-240)/360.,0.,1.);
        const auto pose=[&](int i) {
            const double t=std::min(1.,i/60.);
            return Point3{.2,.2,.30-.01*t};
        };
        check(cup.Set({},pose(k),pi/9+turn*pi*.62),"pose");
        check(liquid.Step(1./720.,&cup),"moving contact");
        near(liquid.Volume(),.0001);
        count=0;
        for (auto a:liquid.Particles()) if (cup.Contains(a.position)) ++count;
        peak=std::max(peak,count);
        if (k==240) check(count>=95,"water captured through tilted opening");
    }
    check(peak>=95 && count==0,"capture and release");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Geometry") geometry();
    else if (name=="Displacement") displacement();
    else if (name=="Contact") contact();
    else if (name=="Pressure") pressure();
    else if (name=="Reaction") reaction();
    else if (name=="Scoop") scoop();
    else return 2;
}
