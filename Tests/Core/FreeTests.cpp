#include "FluidJenda/FreeVessel.h"
#include "FluidJenda/FillSource.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;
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
constexpr Point3 centre{.5,.5,.5};
constexpr VesselGeometry shape{.12,.075,.015,.015,.75};
double dot(Point3 a,Point3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
Point3 cross(Point3 a,Point3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
void rotation()
{
    ParticleSettings s;s.gravity={};s.spacing=.015;
    FreeVessel body;
    ParticleLiquid water;
    const auto q=VesselRotation::Vector({.2,-.4,.7});
    require(water.Prepare(s) && body.Start(shape,centre,q,{.1,-.05,.01},{2,-3,4}),"setup");
    same(body.Local(body.World({.03,.01,-.05})),{.03,.01,-.05});
    require(body.Contains(body.World({0,0,-.02})),"inside");
    const auto first=body.Read();
    for (int i=0;i<500;++i) require(body.Step(water,.002),"spin");
    const auto& r=body.Read();
    same(r.centre,centre+first.velocity);
    same(r.angularMomentum,first.angularMomentum);
    near(dot(r.angularMomentum,r.omega),dot(first.angularMomentum,first.omega));
    near(r.rotation.Rotate({1,0,0}).SquaredLength(),1);
    require((r.omega-first.omega).SquaredLength()>.01,"precession");
}
void impulse()
{
    ParticleSettings s;s.gravity={};s.spacing=.015;
    ParticleLiquid water;
    FreeVessel body;
    const auto q=VesselRotation::Vector({.3,.4,.5});
    require(body.Start(shape,centre,q),"setup");
    const auto p=body.World({.035,.02,-shape.depth+.0073});
    const auto v=q.Rotate({0,0,-1});
    require(water.Reset(s,{{p,v}}) && body.Step(water,.002),"impact");
    const auto& r=body.Read();
    const auto j=(v-water.Particles()[0].velocity)*water.MassKg();
    require(std::abs(j.x*j.y*j.z)>1.e-12,"oblique");
    same(r.velocity*shape.dryMass,j);
    same(r.angularMomentum,cross(p+v*.002-centre,j));
}
void contacts()
{
    ParticleSettings s;s.spacing=.015;
    FreeVessel body;
    ParticleLiquid water;
    require(water.Prepare(s) && body.Start(shape,centre,VesselRotation::Vector({.2,.1,.4})),"setup");
    for (int i=0;i<1400;++i) {
        require(body.Step(water,.001),"fall");
        for (double x:{-.075,.075}) for (double y:{-.075,.075})
            require(body.World({x,y,-.09}).z>=-1.e-9,"bed penetration");
    }
    near(body.Read().velocity.z,0,1.e-8);
    near(body.Read().contactImpulse.z/.001,shape.dryMass*9.81,1.e-7);
    s.gravity={};
    require(water.Prepare(s) && body.Start(shape,{.924,.5,.5},{},{1,.1,0}),"wall setup");
    require(body.Step(water,.002),"wall");
    near(body.Read().velocity.x,0,1.e-6);
    near(body.Read().velocity.y,.1);
}
void feed()
{
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.01;
    FloatingVessel body;
    FillSource pump;
    require(water.Prepare(s) && body.Start(shape,centre) && pump.Start(2.5e-6,1.e-4),"setup");
    require(water.Step(.001) && pump.Advance(water,body,.005),"half");
    near(pump.Pending(),.5e-6);
    require(water.Particles().empty() && pump.Advance(water,body,.03),"dose");
    near(water.Volume(),2.e-6);near(pump.Remaining(),.5e-6);
    near(pump.Pending(),.5e-6);near(water.Time(),.001);
    for (const auto& a:water.Particles()) require(body.Boundary().Contains(a.position),"outside");
    require(!water.Inject(water.Particles()[0]),"duplicate");
    require(!water.Inject({body.Boundary().World({.065,0,-.05}),{}},&body.Boundary()),"solid");
    near(water.Volume(),pump.Delivered());
}
void admit()
{
    Flow grid(2,2,.15);
    VesselGeometry g=shape;g.dryMass=1.6;
    near(FlotationReserve(g,.000425),0);
    Immersion v;
    require(v.Attach(grid,1,1,g,.3) && grid.Advance(.002) && v.Release(grid),"fall");
    const double momentum=v.Read().velocity*g.dryMass;
    require(momentum<0,"gravity");
    near(v.Admit(-1),0);near(v.Admit(.000432),.000432);
    near(v.Read().velocity*v.Read().mass,momentum);
    near(v.Admit(1),g.Capacity()-.000432);near(v.Admit(1),0);
    near(v.Read().velocity*v.Read().mass,momentum);
    near(v.Read().weight,2.68*9.81);
}
void reject()
{
    ParticleSettings s;s.spacing=.01;
    ParticleLiquid water;
    FreeVessel body;
    require(water.Prepare(s) && body.Start(shape,centre,{},{.8,0,0}),"setup");
    require(!body.Start(shape,{},{0,0,0,0}) && !body.Step(water,.01),"rejected");
    same(body.Read().centre,centre);near(water.Time(),0);
    require(water.Reset(s,{{{.1,.2,.3},{0,200,0}}}) && !body.Step(water,.001),"particle rejection");
    same(body.Read().centre,centre);near(water.Time(),0);
    require(body.Start(shape,{.01,.5,.5}) && !body.Step(water,.001),"overlap");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Rotation") rotation();
    else if (name=="Impulse") impulse();
    else if (name=="Contacts") contacts();
    else if (name=="Feed") feed();
    else if (name=="Admit") admit();
    else if (name=="Reject") reject();
    else return 2;
}
