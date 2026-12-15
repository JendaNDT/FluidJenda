#include "Ghost.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace
{
using namespace Wave;
using FluidJenda::State;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << "FAIL " << why << '\n'; std::exit(1);}
}
bool near(double a,double b) {return std::abs(a-b)<1.e-12;}
bool same(State a,State b) {return near(a.h,b.h) && near(a.qx,b.qx) && near(a.qy,b.qy);}

void internalFace()
{
    Flow full(4,4,.25),cut(3,4,.25);
    full.section=1;
    full.sectionFlux.resize(4);
    cut.westGhost.resize(4);
    // Wetting, reverse flow, a bed step and a blocked sill, side by side.
    full.cells[0].water={1,.4,.3};
    full.cells[5].water={.8,-.4,.2};
    full.cells[8].water={.7,.1,-.4};
    full.cells[8].bed=.25;
    full.cells[9].water={.4,-.01,.03};
    full.cells[12].east=2;
    full.cells[13].water={.75,0,0};
    for (int j=0;j<4;++j)
        for (int i=0;i<3;++i) cut.cells[j*3+i]=full.cells[j*4+i+1];
    const double initial=cut.Volume();
    for (int step=1;step<=20;++step) {
        for (int j=0;j<4;++j) cut.westGhost[j]=full.cells[4*j];
        require(full.Step(step*.005) && cut.Step(step*.005),"paired step");
        require(full.time==cut.time && cut.WestExchange().size()==4,"same time and width");
        if (step==1) {
            const auto& q=cut.WestExchange();
            require(q[0].volume>0 && q[0].tangent>0 && q[1].volume<0 && !q[3].active,"signed fluxes");
            require(near(cut.lost,-q[1].volume*.25*.005) && cut.added>0,"separate return and intake");
        }
        for (int j=0;j<4;++j) {
            const auto q=cut.WestExchange()[j],r=full.sectionFlux[j];
            require(q.active==r.active && near(q.volume,r.volume) && near(q.normal,r.normal) &&
                    near(q.tangent,r.tangent),"actual face including bed correction");
            for (int i=0;i<3;++i)
                require(same(full.cells[4*j+i+1].water,cut.cells[3*j+i].water),"downstream state");
        }
        require(near(cut.Volume(),initial+cut.added-cut.lost) &&
                near(cut.added-cut.lost,full.crossed),"signed volume over time");
    }
}

void stillWater()
{
    Flow f(2,1,.125);
    f.cells[0].water.h=f.cells[1].water.h=.75;
    f.westGhost.resize(1);
    auto& a=f.westGhost.front();
    a.bed=.25;
    a.water.h=.5;
    require(f.Advance(.1) && near(f.Volume(),.75*2*.125*.125) &&
            same(f.cells.front().water,{.75,0,0}),"lake at rest on a step");
    require(near(f.WestExchange()[0].normal,9.81*.75*.75/2),"receiving pressure");
    a.water={};
    a.solid=true;
    require(f.Advance(.2) && !f.WestExchange()[0].active &&
            same(f.cells.front().water,{.75,0,0}),"solid exterior reflects");
    a.solid=false;
    a.bed=0;
    require(f.Step(.21) && f.WestExchange()[0].volume<0,"dry exterior allows outflow");
    f.cells[0].water={};
    f.cells[0].solid=true;
    a.water.h=2;
    require(f.Step(.22) && !f.WestExchange()[0].active &&
            same(f.cells[0].water,{}),"interior wall cannot be flooded");
}

void stability()
{
    Flow f(1,1,.125);
    f.westGhost.resize(1);
    f.westGhost.front().water={1,12,-2};
    require(f.Step(1) && near(f.lastDt,.45*.125/(12+std::sqrt(9.81))),"exterior CFL for one column");
    const auto q=f.WestExchange().front();
    const auto state=f.cells.front().water;
    const auto t=f.time;
    f.westFlux.resize(1);
    require(!f.Step(1),"ambiguous input");
    f.westFlux.clear();
    f.westGhost.resize(2);
    require(!f.Step(1),"bad exterior size");
    f.westGhost.resize(1);
    f.westGhost.front().water.h=-1;
    require(!f.Step(1),"invalid depth");
    f.westGhost.front().water={1,NAN,0};
    require(!f.Step(1),"nonfinite input");
    f.westGhost.front().water={1,0,0};
    f.sources.push_back({1,0,1,1,-1});
    require(!f.Step(1) && f.time==t && same(f.cells.front().water,state) &&
            f.WestExchange().front().volume==q.volume,"failed step leaves last exchange intact");
    f.sources.clear();
    f.westGhost.clear();
    require(f.Step(1) && f.WestExchange().empty(),"disable ghost without stale output");
    Flow channel1d(2,1,1);
    channel1d.westGhost.resize(1);
    require(!channel1d.StepMuscl(.1),"unsupported boundary in 1D laboratory");
}

void recording()
{
    Flow source(Width*4,Rows,.25),fine((Width-4)*8,2*Rows,.125);
    require(channel(source,4),"geometry");
    const auto& c=source.cells[3*source.nx+15];
    source.cells[3*source.nx+15].water={.4,-.22,.3};
    std::stringstream frames,states;
    states << std::setprecision(17);
    require(recordOutside(source,frames,states) && readOutside(fine,frames,states,1),"state round trip");
    for (int j:{6,7})
        require(c.bed==fine.westGhost[j].bed && same(c.water,fine.westGhost[j].water),"same parent");
    std::istringstream dry("2,0,0");
    require(readOutside(fine,dry,states,2) && fine.westGhost[6].water.h==0,"reset omitted dry cells");
    for (auto line:{"1,0,0","2,1,0","2,0,257","2,0,1"}) {
        std::istringstream frame(line),missing;
        require(!readOutside(fine,frame,missing,2),"stale, invalid or missing frame");
    }
    for (auto line:{"2,3,1,0,0","1,3,-1,0,0","1,256,1,0,0","1,-1,1,0,0"}) {
        std::istringstream frame("1,0,1"),bad(line);
        require(!readOutside(fine,frame,bad,1),"bad upstream state");
    }
}
}
int main()
{
    internalFace();
    stillWater();
    stability();
    recording();
}
