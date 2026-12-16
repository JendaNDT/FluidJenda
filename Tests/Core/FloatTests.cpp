#include "FluidJenda/FloatingVessel.h"
#include "FluidJenda/HingedVessel.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
void require(bool ok,const char* message)
{
    if (!ok) {std::cerr<<message<<'\n';std::exit(1);}
}
void near(double value,double target,double tolerance=1.e-11)
{
    if (!(std::abs(value-target)<=tolerance)) {
        std::cerr<<value<<" expected "<<target<<'\n';std::exit(1);
    }
}
constexpr Point3 start{.4,.4,.5};
void dry()
{
    ParticleLiquid empty;
    FloatingVessel body;
    ParticleSettings s;
    s.spacing=.01;
    require(empty.Prepare(s) && body.Start({},start,.12,.1,-.5),"dry start");
    HingedVessel fixed;
    HingeSettings mount;
    mount.extraInertia=0;
    require(fixed.Start({},mount),"hinge");
    const double arm=mount.belowRim-body.CentreDepth();
    near(fixed.Inertia(),body.Inertia()+VesselGeometry{}.dryMass*arm*arm);
    constexpr double dt=.001;
    for (int i=1;i<=200;++i) {
        require(body.Step(empty,dt),"ballistic step");
        const auto& r=body.Read();
        near(r.velocity,.1-9.81*i*dt);
        near(r.centre.z,start.z+.1*i*dt-9.81*dt*dt*i*(i-1)/2.);
        near(r.centre.x,start.x);near(r.centre.y,start.y);
        near(r.angle,.12-.5*i*dt);near(r.speed,-.5);
        near(r.waterForce,0);near(r.waterTorque,0);
        near(body.Boundary().Local(r.centre).z,-body.CentreDepth());
    }
}

void strike()
{
    // One particle hitting the floor off-centre. Check total vertical
    // momentum and angular impulse about the dry centre independently.
    for (double arm:{-.025,0.,.025}) {
        FloatingVessel body;
        ParticleLiquid water;
        ParticleSettings s;
        s.spacing=.01;s.gravity={};
        VesselGeometry g;
        require(body.Start(g,start),"strike start");
        auto p=body.Boundary().World({arm,0,-g.depth+.005});
        require(water.Reset(s,{{p,{0,0,-1}}}),"drop");
        require(body.Step(water,.001),"hit");
        const double impulse=water.MassKg()*(water.Particles()[0].velocity.z+1.);
        const auto& r=body.Read();
        require(impulse>0 && r.velocity<0,"reaction");
        near(g.dryMass*r.velocity,-impulse);
        near(body.Inertia()*r.speed,arm*impulse);
        near(r.waterTorque*.001,arm*impulse);
        const auto before=r;
        require(body.Step(water,.001),"step after hit");
        near(r.centre.z,start.z+before.velocity*.001);
        near(r.angle,before.speed*.001);
    }
}

void tank()
{
    ParticleLiquid water;
    ParticleSettings s;
    s.spacing=.015;s.mirrorWalls=true;s.upper={.36,.27,.36};
    std::vector<LiquidParticle> samples;
    for (int k=0;k<8;++k) for (int j=0;j<18;++j) for (int i=0;i<24;++i)
        samples.push_back({Point3{i+.5,j+.5,k+.5}*s.spacing,{}});
    FloatingVessel body;
    VesselGeometry g{.12,.075,.015,.015,.75};
    require(body.Start(g,{.18,.135,.18},.21) && water.Reset(s,samples),"tank start");
    double total=0;
    for (int i=0;i<288;++i) {
        require(body.Step(water,1./480),"wet step");
        if (i>=192) total+=body.Read().waterForce;
    }
    const auto& r=body.Read();
    require(std::abs(r.angle)<.05 && std::abs(r.speed)<1.,"return toward upright");
    const double bottom=.12+g.dryMass/1000*(1./(.36*.27)-1./g.Area());
    near(r.centre.z+body.CentreDepth()-g.Height(),bottom,.005);
    near(total/96.,g.dryMass*9.81,.5);
    near(water.Volume(),.011664);
    for (const auto& a:water.Particles()) require(!body.Boundary().Contains(a.position),"dry cavity");
}

void smoothing()
{
    ParticleSettings s;
    s.spacing=.01;s.gravity={};s.smoothing=.36;
    const auto run=[&](double hz,double dt) {
        ParticleLiquid water;
        s.smoothingHz=hz;
        require(water.Reset(s,{{{.3,.3,.3},{0,1,0}},{{.31,.3,.3},{0,-1,0}}}),"pair");
        require(water.Step(dt),"pair step");
        const auto& a=water.Particles();
        near(a[0].velocity.y,-a[1].velocity.y);
        return 1.-a[0].velocity.y;
    };
    const double base=run(0,.001);
    require(base>0,"damping");
    near(run(1000,.001),base);
    near(run(500,.001),base*(1.-std::sqrt(1.-s.smoothing))/s.smoothing);
    ParticleLiquid water;
    s.smoothingHz=-1;
    require(!water.Prepare(s),"negative rate");
    s.smoothingHz=std::numeric_limits<double>::quiet_NaN();
    require(!water.Prepare(s),"nan rate");
}

void guards()
{
    FloatingVessel body;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.01;
    require(water.Prepare(s) && !body.Step(water,.001),"empty body");
    require(body.Start({},start),"valid");
    VesselGeometry g;
    g.dryMass=0;
    require(!body.Start(g,start) && !body.Start({},start,0,std::numeric_limits<double>::infinity()),"bad input");
    require(!body.Step(water,-.1) && !body.Step(water,.02),"bad step");
    require(water.Reset(s,{{{.2,.2,.2},{0,0,20}}}) && !body.Step(water,.001),"particle rejection");
    near(body.Read().centre.z,start.z);near(body.Read().velocity,0);near(water.Time(),0);
    require(water.Prepare(s) && body.Start({},start,0,3,40) && !body.Step(water,.002),"combined travel");
    require(body.Start({},{.5,.5,.005}) && !body.Step(water,.001),"out of box");
    near(water.Time(),0);
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view test=argv[1];
    if (test=="Dry") dry();
    else if (test=="Impulse") strike();
    else if (test=="Tank") tank();
    else if (test=="Smoothing") smoothing();
    else if (test=="Reject") guards();
    else return 2;
}
