#include "FluidJenda/FloatingVessel.h"
#include "FluidJenda/FreeVessel.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
using Exterior=OpenVessel::Exterior;
constexpr auto flush=OpenVessel::Rim::Flush;
constexpr VesselGeometry shape{.12,.075,.015,.015,1.6};
constexpr Point3 centre{.5,.5,.5};
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double a,double b,double tolerance=1.e-11)
{
    if (!(std::abs(a-b)<=tolerance)) {std::cerr<<a<<" expected "<<b<<'\n';std::exit(1);}
}
void same(Point3 a,Point3 b)
{
    near(a.x,b.x);near(a.y,b.y);near(a.z,b.z);
}

void geometry()
{
    OpenVessel original;
    require(original.Set(shape,centre,.41,flush),"original");
    for (auto outside:{Exterior::Kernel,Exterior::HalfKernel,Exterior::Contact}) {
        OpenVessel cup;
        require(cup.Set(shape,centre,.41,flush,outside),"pose");
        const auto inside=cup.World({.055,0,-.07});
        const auto a=cup.SupportAt(inside,.01),b=original.SupportAt(inside,.01);
        require(b.density>0,"inner wall");
        near(a.density,b.density);same(a.push,b.push);
        for (auto local:{Point3{0,0,-.095},Point3{.08,0,-.04},Point3{.08,.08,-.095}}) {
            const auto p=cup.World(local);
            const auto u=cup.SupportAt(p,.01),v=original.SupportAt(p,.01);
            const double scale=outside==Exterior::Contact?0.:outside==Exterior::HalfKernel?.5:1.;
            require(v.density>0,"outer wall");
            near(u.density,scale*v.density);same(u.push,v.push*scale);
        }
        auto p=cup.World({0,0,-.091});
        require(cup.Project(p,.0048),"solid wall");
        same(cup.Local(p),{0,0,-.0948});
        require(!cup.Set(shape,{},.7,flush,static_cast<Exterior>(99)),"bad mode");
        same(cup.World({}),centre);
    }
}
void gradient()
{
    OpenVessel cup;
    require(cup.Set(shape,centre,-.6,flush,Exterior::HalfKernel),"pose");
    const auto p=cup.World({.080,0,-.096});
    const auto q=cup.SupportAt(p,.01);
    auto derivative=[&](Point3 e) {
        const double h=1.e-7;
        return -.01*(cup.SupportAt(p+e*h,.01).density-cup.SupportAt(p-e*h,.01).density)/(2*h);
    };
    near(q.push.x,derivative({1,0,0}),1.e-8);
    near(q.push.y,derivative({0,1,0}),1.e-8);
    near(q.push.z,derivative({0,0,1}),1.e-8);
}
void reactions()
{
    OpenVessel cup;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.01;s.gravity={};
    const double dt=.001;
    for (auto outside:{Exterior::Kernel,Exterior::HalfKernel,Exterior::Contact}) {
        require(cup.Set(shape,centre,0,flush,outside),"pose");
        std::vector<LiquidParticle> particles;
        for (int i=-1;i<=1;++i) for (int j=-1;j<=1;++j) for (int k=0;k<2;++k)
            particles.push_back({cup.World({.009*i,.009*j,-.095-k*.009}),{0,0,.4}});
        require(water.Reset(s,particles) && water.Step(dt,&cup),"impact");
        Point3 lost;
        for (const auto& a:water.Particles()) lost=lost+(Point3{0,0,.4}-a.velocity)*.001;
        same(lost,water.BoundaryImpulse());
        const auto density=water.BoundaryDensityImpulse();
        if (outside==Exterior::Contact) same(density,{});
        else require(density.z>0,"missing pressure");
        require((lost-density).z>0,"missing contact");
        require(!water.Step(-dt,&cup),"bad step");
        same(density,water.BoundaryDensityImpulse());
        require(water.Prepare(s) && water.Step(dt,&cup),"empty");
        same(water.BoundaryDensityImpulse(),{});
    }
}
void split()
{
    // Equal and opposite contacts should cancel only in the net impulse.
    struct Slab final : ParticleBoundary {
        bool Project(Point3& p,double r) const override {
            p.z=p.z<.5?std::min(p.z,.45-r):std::max(p.z,.55+r);
            return true;
        }
        WallSample SupportAt(Point3 p,double) const override {
            return {3.,{0,0,p.z<.5?-1.:1.}};
        }
    } slab;
    ParticleSettings s;s.spacing=.01;s.gravity={};s.iterations=1;
    ParticleLiquid water;
    const LiquidParticle a{{.5,.5,.446},{}},b{{.5,.5,.554},{}};
    for (auto pair:{false,true}) {
        auto samples=std::vector<LiquidParticle>{a};
        if (pair) samples.push_back(b);
        require(water.Reset(s,samples),"reset slab");
        near(water.UpwardImpulse(),0);near(water.UpwardDensityImpulse(),0);
        require(water.Step(.001,&slab),"step slab");
        const auto up=water.UpwardImpulse(),pressure=water.UpwardDensityImpulse();
        require(pressure>0,"density contribution");
        near(up-pressure,.0008);
        near(up,-.001*water.Particles()[0].velocity.z);
        near(water.BoundaryImpulse().z,pair?0:up);
        near(water.BoundaryDensityImpulse().z,pair?0:pressure);
        require(!water.Step(.2,&slab),"reject");
        near(water.UpwardImpulse(),up);near(water.UpwardDensityImpulse(),pressure);
        require(water.Step(.0001),"no wall");
        near(water.UpwardImpulse(),0);near(water.UpwardDensityImpulse(),0);
    }
}
void clearance()
{
    ParticleLiquid water;
    ParticleSettings s;
    s.spacing=.01;
    s.gravity={};
    const double base=centre.z-shape.Height();
    const Point3 p{centre.x,centre.y,base-.004};
    OpenVessel cup;
    require(cup.Set(shape,centre,0,flush,Exterior::Contact),"cup");
    for (double ratio:{.48,.38,.5}) {
        s.contactRadius=ratio;
        require(water.Reset(s,{{p,{}}}) && water.Step(.002,&cup),"particle under base");
        near(water.ContactRadius(),ratio*s.spacing);
        const double displacement=std::max(0.,ratio*s.spacing-.004);
        near(water.Particles()[0].position.z,p.z-displacement);
        near(water.BoundaryImpulse().z,water.MassKg()*displacement/.002);
        near(water.BoundaryDensityImpulse().z,0);
        require(water.Prepare(s),"empty domain");
        require(water.Inject({p,{}},&cup)==(ratio<.4),"injection clearance");
        require(!water.Inject({{.5,.5,.004},{}},nullptr),"box clearance changed");
    }
    for (double invalid:{0.,-.1,.501,std::numeric_limits<double>::quiet_NaN()}) {
        s.contactRadius=invalid;
        require(!water.Prepare(s) && !water.Reset(s,{{p,{}}}),"invalid clearance");
        near(water.ContactRadius(),.005);
    }
}

void coupling()
{
    FloatingVessel guided;
    FreeVessel free;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.01;s.gravity={};
    require(water.Prepare(s),"domain");
    for (auto outside:{Exterior::Contact,Exterior::HalfKernel}) {
        require(guided.Start(shape,centre,0,0,0,flush,outside) &&
                free.Start(shape,centre,{},{},{},0,outside),"start");
        require(guided.Step(water,.001) && free.Step(water,.001),"step");
        const auto p=free.World({0,0,-.095});
        const auto a=guided.Boundary().SupportAt(p,.01),b=free.SupportAt(p,.01);
        same(a.push,b.push);near(a.density,b.density);
        require((a.density==0)==(outside==Exterior::Contact),"mode lost");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Geometry") geometry();
    else if (name=="Gradient") gradient();
    else if (name=="Reactions") reactions();
    else if (name=="Split") split();
    else if (name=="Clearance") clearance();
    else if (name=="Coupling") coupling();
    else return 2;
}
