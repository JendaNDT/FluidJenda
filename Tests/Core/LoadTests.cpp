#include "FluidJenda/VesselLoad.h"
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
void placement()
{
    ParticleSettings s;s.spacing=.015;
    FloatingVessel body;
    require(body.Start(shape,centre,.4,.7,-2),"body");
    std::vector<LiquidParticle> load;
    require(VesselLoad::MakeFill(body,s,2,0,.002,load) && load.size()==128,"layers");
    for (const auto& a:load) {
        const auto d=a.position-centre;
        require(body.Boundary().Contains(a.position),"outside");
        same(a.velocity,{-2*d.z,0,.7+2*d.x});
    }
    VesselLoad meter;
    ParticleLiquid water;
    require(water.Reset(s,load) && meter.Begin(body,water),"track");
    const auto& r=meter.Read();
    const auto average=body.Boundary().World({0,0,-.06});
    near(r.inside,.000432);near(r.massKg,1.182);
    same(r.waterCentre,average);
    same(r.combinedCentre,(centre*.75+average*.432)*(1./1.182));
    require(VesselLoad::MakeFill(body,s,2,288,1./480,load),"relax");
    require(load.size()==128,"relax lost samples");
    for (const auto& a:load) require(body.Boundary().Contains(a.position),"relax outside");
}
void exchange()
{
    FloatingVessel body;
    ParticleSettings s;s.spacing=.01;s.gravity={};
    require(body.Start(shape,centre),"upright");
    const auto& cup=body.Boundary();
    // Two simultaneous opposite crossings leave the inside volume unchanged.
    ParticleLiquid water;
    require(water.Reset(s,{{cup.World({.03,0,-.001}),{.5,0,1}},
                           {cup.World({-.03,0,.001}),{0,0,-1}}}),"particles");
    VesselLoad meter;
    require(meter.Begin(body,water),"track");
    near(meter.InitialVolume(),1.e-6);
    require(meter.WasInside(0) && !meter.WasInside(1),"origins");
    const auto& r=meter.Read();
    near(r.waterCentre.x,.53);
    require(water.Step(.002,&cup) && meter.Sample(body,water),"swap");
    near(r.inside,meter.InitialVolume());near(r.originalInside,0);
    near(r.fromOutside,1.e-6);near(r.originalAbove,1.e-6);near(r.originalAway,0);
    near(r.waterCentre.x,.47);
    for (int i=0;i<48;++i) require(water.Step(.002,&cup),"travel");
    require(meter.Sample(body,water),"measure escaped");
    near(r.originalAway,1.e-6);near(r.originalAbove,0);
    near(r.inside,r.fromOutside);
}
void freeFall()
{
    FloatingVessel body;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.015;
    std::vector<LiquidParticle> load;
    require(body.Start(shape,centre,.2) && VesselLoad::MakeFill(body,s,2,288,1./480,load),"prepare");
    require(water.Reset(s,load),"drop");
    VesselLoad meter;
    require(meter.Begin(body,water),"track");
    // All water belongs to the load. No wall of the outer box is nearby.
    for (int i=1;i<=60;++i) {
        require(body.Step(water,.001) && meter.Sample(body,water),"advance");
        double momentum=shape.dryMass*body.Read().velocity;
        for (const auto& a:water.Particles()) momentum+=a.velocity.z*.003375;
        near(momentum,-9.81*.001*i*1.182,1.e-8);
        near(meter.Read().inside,.000432);
    }
}
void floorStop()
{
    ParticleLiquid empty;
    ParticleSettings s;s.spacing=.01;
    FloatingVessel body;
    require(empty.Prepare(s) && body.Start(shape,centre),"geometry");
    const double height=shape.Height()-body.CentreDepth();
    for (double angle:{0.,.1,-.1}) {
        const double z=.0102+height*std::cos(angle)+.075*std::abs(std::sin(angle));
        require(body.Start(shape,{.5,.5,z},angle,-.4),"fall");
        require(body.Step(empty,.001,true),"support step");
        const auto& r=body.Read();
        near(r.waterForce,0);near(r.waterTorque,0);
        require(r.supportForce>0,"support missing");
        near(shape.dryMass*(r.velocity+.4+.00981),r.supportForce*.001);
        near(body.Inertia()*r.speed,r.supportTorque*.001);
        require(angle*r.supportTorque<=0,"reaction direction");
        for (double side:{-.075,.075})
            require(body.Boundary().World({side,0,-.09}).z>=.01-1.e-10,"breached stop");
        if (!angle) near(r.speed,0,1.e-8);
        require(body.Start(shape,{.5,.5,z},angle,-.4) && body.Step(empty,.001),"legacy step");
        near(body.Read().supportForce,0);
    }
}
void guards()
{
    FloatingVessel body;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.015;
    VesselLoad meter;
    require(!meter.Begin(body,water) && body.Start(shape,centre),"start");
    require(water.Prepare(s) && !meter.Sample(body,water) && meter.Begin(body,water),"empty");
    same(meter.Read().combinedCentre,centre);near(meter.Read().massKg,.75);
    std::vector<LiquidParticle> samples{{centre,{}}};
    require(!VesselLoad::MakeFill(body,s,6,0,.001,samples),"overfill");
    s.spacing=.017;
    require(!VesselLoad::MakeFill(body,s,1,0,.001,samples),"nonintegral width");
    require(samples.size()==1,"modified on failure");
    require(water.Reset(s,samples) && !meter.Sample(body,water),"changed solver");
    near(meter.Read().inside,0);
    require(VesselLoad::MakeFill(body,s,0,0,.001,samples) && samples.empty(),"unload");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view key=argv[1];
    if (key=="Placement") placement();
    else if (key=="Exchange") exchange();
    else if (key=="FreeFall") freeFall();
    else if (key=="Floor") floorStop();
    else if (key=="Reject") guards();
    else return 2;
}
