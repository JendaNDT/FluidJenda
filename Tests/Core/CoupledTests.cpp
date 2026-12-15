#include "FluidJenda/Flow.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace FluidJenda;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << "FAIL " << why << '\n'; std::exit(1);}
}
bool near(double x,double y) {return std::abs(x-y)<1.e-12;}
bool equal(State a,State b) {return a.h==b.h && a.qx==b.qx && a.qy==b.qy;}

void splitUniform()
{
    Flow a(2,3,.25),b(4,3,.25),all(6,3,.25);
    for (int j=0;j<3;++j) for (int i=0;i<6;++i) {
        auto& c=all.cells[6*j+i];
        c.bed=.03*(i+j);
        if (i<4) c.water={1.-.15*i,.1*(j-1),.01*i};
        if (i==1 && j==1) c.east=1.5;
        if (i<2) a.cells[j*2+i]=c;
        else b.cells[j*4+i-2]=c;
    }
    all.section=2;
    all.openEast=b.openEast=true;
    all.roughness=a.roughness=b.roughness=.024;
    const auto initial=all.Volume();
    double passed=0;
    for (int n=0;n<40;++n) {
        InterfaceTransfer q;
        require(a.StepCoupled(b,2,q) && all.Step(2),"paired uniform step");
        require(all.time==a.time && a.time==b.time && a.lastDt==b.lastDt,"common CFL");
        passed+=q.Net();
        require(near(passed,all.crossed) && near(a.Volume()+b.Volume()+b.lost,initial),"common balance");
        for (int j=0;j<3;++j) for (int i=0;i<6;++i)
            require(equal(all.cells[j*6+i].water,(i<2?a.cells[j*2+i]:b.cells[j*4+i-2]).water),
                    "uniform interface agrees with internal face");
    }
}

void stillLake()
{
    Flow a(3,2,.25),b(4,4,.125);
    for (auto& c:a.cells) c.water.h=1;
    for (int i=0;i<16;++i) {
        auto& c=b.cells[i];
        c.bed=(i/4)*.25;
        c.water.h=1-c.bed;
    }
    a.cells[2].east=.8;
    b.cells[8].solid=true;
    b.cells[8].water={};
    const auto left=a.Volume(),right=b.Volume();
    InterfaceTransfer q;
    for (int i=0;i<50;++i) {
        require(a.StepCoupled(b,1,q),"lake with bed step");
        require(near(q.forward,0) && near(q.reverse,0),"no transport at rest");
        require(!b.WestExchange()[2].active,"partial wall");
        require(!near(q.westNormal,q.eastNormal),"pressure on each bed");
        for (const auto* f:{&a,&b}) for (const auto& c:f->cells)
            require(near(c.water.qx,0) && near(c.water.qy,0),"no spurious flow");
    }
    require(near(left,a.Volume()) && near(right,b.Volume()),"still lake volumes");
}

void opposing()
{
    Flow a(1,1,.25),b(1,2,.125);
    a.cells[0].water={1,0,.2};
    b.cells[1].water={2,0,-.3};
    const double up=a.Volume(),down=b.Volume();
    InterfaceTransfer q;
    require(a.StepCoupled(b,1,q),"two opposed flows");
    const double dt=.4*.125/(2*std::sqrt(9.81*2)+.15);
    require(near(dt,a.lastDt) && near(q.forward,.5*std::sqrt(9.81)*.125*dt) &&
            near(q.reverse,.5*std::sqrt(9.81*2)*.125*dt),"individual subface rates");
    require(near(q.westNormal,q.eastNormal) && q.tangent>0,"flat momentum");
    require(near(q.Net(),up-a.Volume()) && near(q.Net(),b.Volume()-down),"both volumes");
    // The dry south wall exerts no pressure. The wet north wall contributes
    // a separate negative y impulse, even though no water crosses it.
    const double northPressure=.5*9.81*2*2*.125*dt;
    require(near(q.tangent,(.2-a.cells[0].water.qy)*.25*.25) &&
            near(q.tangent,(b.cells[0].water.qy+b.cells[1].water.qy+.3)*.125*.125+northPressure),"lateral impulse");
    require(a.added==0 && a.lost==0 && b.added==0 && b.lost==0,"not external sources");
    const auto oldQ=b.WestExchange()[1];
    b.cells[0].solid=true;
    b.cells[0].water={};
    b.cells[1].water={};
    require(a.StepCoupled(b,1,q) && q.forward>0 && q.reverse==0 &&
            !b.WestExchange()[0].active && b.WestExchange()[1].volume>0 && oldQ.volume<0,
            "feedback responds to changed state, including wetting next to a wall");
}

void rejection()
{
    InterfaceTransfer q;
    q.forward=7;
    Flow a(2,1,.25),b(2,2,.125),bad(2,3,.125),wrong(2,2,.25);
    require(!a.StepCoupled(a,1,q) && !a.StepCoupled(bad,1,q) && !a.StepCoupled(wrong,1,q),"alignment");
    b.time=.01;
    require(!a.StepCoupled(b,1,q),"unsynchronized clocks");
    b.time=0;
    b.dry=1.e-8;
    require(!a.StepCoupled(b,1,q),"different dry thresholds");
    b.dry=a.dry;
    a.openEast=true;
    require(!a.StepCoupled(b,1,q),"outlet on join");
    a.openEast=false;
    b.westGhost.resize(2);
    require(!a.StepCoupled(b,1,q),"ghost on join");
    b.westGhost.clear();
    b.westFlux.resize(2);
    require(!a.StepCoupled(b,1,q),"imposed flux on join");
    b.westFlux.clear();
    a.westFlux={{-1,0,0,true}};
    b.cells[0].water.h=1;
    require(!a.StepCoupled(b,1,q) && a.time==0 && b.time==0 && b.cells[0].water.h==1 &&
            q.forward==7 && a.lost==0 && b.WestExchange().empty(),"no update after exhausted retries");
    a.cells[0].water.h=.01;
    a.cells[1].water.h=.1;
    const double initial=a.Volume()+b.Volume();
    b.sources.push_back({.004,.012,.02,.02,3});
    require(a.StepCoupled(b,1,q) && a.lastDt==.002 && b.lastDt==.002 &&
            a.steps==1 && b.steps==1 && near(a.lost,.002*.25),"shorten both steps on retry");
    require(near(initial,a.Volume()+b.Volume()+a.lost),"single accepted transfer");
    a.westFlux.clear();
    require(a.StepCoupled(b,1,q) && a.time==.004 && b.added==0,"respect source start");
    require(a.StepCoupled(b,1,q) && a.time==.012 && near(b.added,.008*.02),"external source exactly once");
    const auto t=a.time,old=q.Net(),rate=b.WestExchange()[0].volume;
    const auto state=a.cells[1].water;
    // Fail during evaluation of the second grid, after the first has a
    // valid candidate. Finite source rates together overflow one cell.
    const auto right=b.cells[0].water;
    const auto evaluations=b.evaluations;
    const auto added=b.added;
    b.sources.assign(20,{t,1,1.e308,1.e308,0});
    require(!a.StepCoupled(b,1,q) && b.evaluations==evaluations+1 &&
            a.time==t && b.time==t && b.added==added && equal(a.cells[1].water,state) &&
            equal(b.cells[0].water,right) && q.Net()==old && b.WestExchange()[0].volume==rate,
            "failure preserves both grids and last exchange");
}
}
int main()
{
    splitUniform();
    stillLake();
    opposing();
    rejection();
}
