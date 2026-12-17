#include "FluidJenda/Particles.h"
#include "Pour.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
void require(bool ok,const char* why)
{
    if (!ok) { std::cerr<<why<<'\n';std::exit(1); }
}
void near(double x,double value,double tol)
{
    if (!(std::abs(x-value)<=tol)) {
        std::cerr<<x<<" vs "<<value<<" tolerance "<<tol<<'\n';
        std::exit(1);
    }
}
void fall()
{
    ParticleLiquid sim;
    require(sim.Reset({},{{{.3,.3,.8},{.3,.1,0}}}),"single particle");
    for (int i=0;i<100;++i) require(sim.Step(.001),"flight");
    const auto p=sim.Particles().front();
    near(p.position.x,.33,1.e-10);
    near(p.position.y,.31,1.e-10);
    near(p.position.z,.8-9.81*.001*.001*5050,1.e-10);
    near(p.velocity.z,-.981,1.e-9);
    for (int i=0;i<500;++i) require(sim.Step(.001),"floor");
    near(sim.Particles()[0].position.z,sim.ContactRadius(),1.e-11);
    near(sim.Particles()[0].velocity.z,0,1.e-10);
}
void zeroVelocities()
{
    struct Plane final : ParticleBoundary {
        bool Project(Point3& p,double) const override {
            p.z=std::max(.4,p.z);
            return true;
        }
    } plane;
    ParticleLiquid reference;
    reference.ZeroVelocities();
    require(reference.Particles().empty(),"empty domain");
    require(reference.Reset({},{{{.3,.3,.4},{.1,.2,0}},{{.7,.7,.8},{.3,-.2,.1}}}),
            "two independent particles");
    require(reference.Step(.002,&plane),"prepare state");
    const auto old=reference.Particles();
    const auto impulse=reference.BoundaryImpulse();
    require(impulse.SquaredLength()>0,"nonzero previous reaction");
    auto stopped=reference;
    stopped.ZeroVelocities();
    stopped.ZeroVelocities();
    require(stopped.Time()==reference.Time() && stopped.Volume()==reference.Volume() &&
            stopped.Particles().size()==old.size(),"clock, volume, count");
    near((stopped.BoundaryImpulse()-impulse).SquaredLength(),0,0);
    for (std::size_t i=0;i<old.size();++i) {
        near((stopped.Particles()[i].position-old[i].position).SquaredLength(),0,0);
        near(stopped.Particles()[i].velocity.SquaredLength(),0,0);
        near((reference.Particles()[i].velocity-old[i].velocity).SquaredLength(),0,0);
    }
    require(stopped.Step(.002,&plane),"resume");
    const auto& free=stopped.Particles()[1];
    near(free.position.x,old[1].position.x,0);
    near(free.position.y,old[1].position.y,0);
    near(free.velocity.z,-9.81*.002,1.e-10);
    near(free.position.z,old[1].position.z-9.81*.002*.002,1.e-12);
}
void exchange()
{
    ParticleLiquid sim;
    ParticleSettings s;
    s.gravity={};
    require(sim.Reset(s,{{{.4,.4,.4},{.1,.2,-.4}},{{.434,.4,.4},{-.2,.1,.3}}}),"pair");
    require(sim.Step(.005),"contact");
    const auto a=sim.Particles()[0],b=sim.Particles()[1];
    require((a.position-b.position).SquaredLength()>.043*.043,"pair stayed compressed");
    const auto v=a.velocity+b.velocity;
    near(v.x,-.1,1.e-10);
    near(v.y,.3,1.e-10);
    near(v.z,-.1,1.e-10);
}
void separation()
{
    ParticleSettings s;
    s.gravity={};s.iterations=1;s.smoothing=0;
    const std::vector<LiquidParticle> pair={{{.4,.4,.4},{}},{{.435,.4,.4},{}}};
    // At this density the compression constraint is inactive. The change
    // of distance in one iteration must be twice the single-sample offset.
    for (PairSeparation rule: {PairSeparation{}, {0,.9}, {.0042,.9}, {.5,.8}, {.42,.6}}) {
        ParticleLiquid sim;
        s.separation=rule;
        require(sim.Reset(s,pair) && sim.Step(.002),"pair setting");
        const auto& a=sim.Particles();
        const double expected=.035+2*rule.strength*std::max(0.,rule.distance*s.spacing-.035);
        near(a[1].position.x-a[0].position.x,expected,1.e-12);
        near(a[0].velocity.x+a[1].velocity.x,0,1.e-12);
        near(sim.Volume(),.00025,1.e-14);
    }
    ParticleLiquid sim;
    s.separation={0,.9};
    require(sim.Reset(s,pair) && sim.Step(.002),"no correction");
    require(sim.SetSeparation({.5,.9}),"live change");
    const double nan=std::numeric_limits<double>::quiet_NaN();
    for (PairSeparation invalid: {PairSeparation{nan,.9}, {.51,.9}, {-.01,.9},
                                  {.1,nan}, {.1,0}, {.1,1.01}}) {
        s.separation=invalid;
        require(!sim.SetSeparation(invalid) && !sim.Reset(s,pair),"invalid correction");
    }
    near(sim.Time(),.002,0);
    near(sim.Particles()[0].position.x,.4,0);
    require(sim.Step(.002),"valid setting survived");
    near(sim.Particles()[1].position.x-sim.Particles()[0].position.x,.045,1.e-12);
    // Turning off pair repulsion must not switch off the density solve.
    s.separation={0,.9};
    std::vector<LiquidParticle> block;
    for (int i=0;i<3;++i) for (int j=0;j<3;++j) for (int k=0;k<3;++k)
        block.push_back({{.4+i*.045,.4+j*.045,.4+k*.045},{}});
    require(sim.Reset(s,block) && sim.Step(.002),"compressed block");
    require(sim.Particles()[0].position.x<.4,"missing pressure");
}
void layers()
{
    ParticleLiquid sim;
    ParticleSettings s;
    s.gravity={};
    require(sim.Reset(s,{{{.3,.3,.2},{0.,.1,0.}},{{.3,.3,.8},{0.,-.1,0.}}}),"layers");
    for (int k=0;k<100;++k) require(sim.Step(.005),"independent flows");
    near(sim.Particles()[0].position.y,.35,1.e-10);
    near(sim.Particles()[1].position.y,.25,1.e-10);
    near(sim.Particles()[0].position.z,.2,1.e-12);
    near(sim.Particles()[1].position.z,.8,1.e-12);
}
void invalid()
{
    struct Fault final : ParticleBoundary {
        bool Project(Point3& q,double) const override {
            q.x=std::numeric_limits<double>::quiet_NaN();return true;
        }
    } bad;
    ParticleLiquid sim;
    require(!sim.Step(.01),"empty");
    require(sim.Reset({},{{{.5,.4,.6},{0,0,-1}}}),"reset");
    ParticleSettings s;
    s.spacing=0;
    require(!sim.Reset(s,{}),"invalid setup");
    require(!sim.Step(-.001) && !sim.Step(.1) && !sim.Step(.001,&bad),"bad step accepted");
    near(sim.Time(),0,0);
    near(sim.Particles()[0].position.z,.6,0);
    require(sim.Step(.001),"recovery");
    require(sim.Reset({},{{{.5,.4,.6},{}},{{.5,.4,.6},{}}}),"coincident setup");
    require(!sim.Step(.001),"zero length contact");
}
void pour(int tilt)
{
    Pour::Demo demo;
    require(demo.Reset(),"prepare litre");
    near(demo.liquid.Volume(),.001,1.e-14);
    near(demo.liquid.MassKg(),1,1.e-12);
    int inFlight=0;
    const int steps=tilt?2040:300;
    std::vector<bool> wasInside(Pour::Count,true);
    const int holdUntil=tilt==90?1050:1140;
    for (int k=0;k<steps;++k) {
        if (!demo.Step(k>=120 && k<holdUntil ? tilt : 0.)) {
            std::cerr<<"rejected at "<<k<<'\n';std::exit(1);
        }
        const auto t=demo.Measure();
        require(t.inside+t.between+t.below==Pour::Count,"particle count");
        if (!tilt || k<120) require(t.inside==Pour::Count,"leak");
        inFlight=std::max(inFlight,t.between);
        std::size_t index=0;
        for (const auto& p:demo.liquid.Particles()) {
            auto pos=p.position;
            const bool inside=demo.jug.Contains(pos);
            if (wasInside[index] && !inside)
                require(demo.jug.Local(pos).z>=0,"particle did not escape through opening");
            wasInside[index++]=inside;
            demo.jug.Project(pos,demo.liquid.ContactRadius());
            require((pos-p.position).SquaredLength()<1.e-18,"point inside jug wall");
        }
    }
    near(demo.jug.angle,0.,1.e-10);
    const auto end=demo.Measure();
    std::cout<<"ml inside "<<end.inside<<", between "<<end.between<<", below "<<end.below
             <<", max transit "<<inFlight<<'\n';
    near(demo.liquid.Time(),double(steps)/Pour::Hz,1.e-10);
    if (tilt) require(inFlight>0 && end.between==0,"missing or unfinished transfer");
    if (tilt==90) require(end.inside>0 && end.below>500,"expected partial transfer");
    if (tilt==120) require(end.below==Pour::Count,"expected full transfer");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view test=argv[1];
    if (test=="Fall") fall();
    else if (test=="ZeroVelocities") zeroVelocities();
    else if (test=="Momentum") exchange();
    else if (test=="Separation") separation();
    else if (test=="Reject") invalid();
    else if (test=="Layers") layers();
    else if (test=="Jug") pour(0);
    else if (test=="Partial") pour(90);
    else if (test=="Pour") pour(120);
    else return 1;
    return 0;
}
