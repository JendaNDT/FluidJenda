#include "FluidJenda/Observations.h"
#include "WaveTrips.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace FluidJenda;
namespace {
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << why << '\n'; std::exit(1);}
}
void terrain()
{
    Flow f(5,2,1);
    f.cells[0].water.h=.75;
    f.cells[1].water.h=.25;
    for (int i=0;i<5;++i) f.cells[i].north=1;
    f.cells[2].east=.75;
    const auto volume=f.Volume();
    require(!f.EditTerrain({{0,2,true}},.25) && f.cells[2].water.h==0 && !f.cells[0].solid,
            "A ridge blocks distant space. Roll back the whole edit");
    f.cells[2].east=.74;
    require(f.EditTerrain({{0,2,true}},.25) && f.cells[0].solid && f.cells[4].water.h==.25 &&
            f.cells[5].water.h==0 && f.Volume()==volume,"spill past a full cell without crossing a wall");
    Flow bent(2,3,1);
    bent.cells[0].water.h=1;
    bent.cells[2].solid=true;
    bent.cells[3].bed=1;
    require(!bent.EditTerrain({{0,1,true}},.5),"no diagonal teleport");
    require(bent.EditTerrain({{3,0},{0,1,true}},.5) && bent.cells[3].water.h==.5,
            "connected path on edited terrain");
    bent.sources.push_back({1,2,1,1,4});
    require(!bent.EditTerrain({{4,1,true}},.5),"do not strand an active source");
}
void wall(bool diagonal)
{
    Flow f(12,6,.5);
    for (int y=0;y<f.ny;++y) {
        const int edge=diagonal?y+3:6;
        for (int x=0;x<edge;++x) f.cells[y*f.nx+x].water.h=.5;
        f.cells[y*f.nx+edge-1].east=1;
        if (diagonal) f.cells[y*f.nx+edge].north=1;
    }
    const double start=f.Volume();
    require(f.Advance(4),"T20 advance");
    for (int y=0;y<f.ny;++y) {
        const double edge=(diagonal?y+3:6)*.5;
        const auto wet=SampleFlow(f,{edge-.001,(y+.5)*.5,0,4,.1});
        const auto dry=SampleFlow(f,{edge+.001,(y+.5)*.5,0,4,.1});
        require(wet.Status==WaterStatus::Wet && wet.Reading->Depth==.5 &&
                dry.Status==WaterStatus::Dry && !dry.Reading->Surface,"T20 no cross-wall blending");
    }
    require(ReadWaterBudget(f,start)->residual==0,"T20 budget");
}
void readings()
{
    Flow f(2,2,.5);
    f.cells[0].water={.2,.4,-.1};
    const auto q=SampleFlow(f,{-1,2,7,.25,.25},7,-1,2);
    require(q.Reading && q.Reading->VelocityX==2 && q.Reading->VelocityY==-.5,"metric reading");
    require(SampleFlow(f,{0,0,0,.26,.25}).Status==WaterStatus::Stale &&
            SampleFlow(f,{1,0,0,0,0}).Status==WaterStatus::Outside &&
            SampleFlow(f,{0,0,2,0,0}).Status==WaterStatus::Outside &&
            SampleFlow(f,{0,0,0,-1,0}).Status==WaterStatus::Invalid,"invalid query");
    f.cells[0].water.h=std::numeric_limits<double>::quiet_NaN();
    require(!SampleFlow(f,{0,0,0,0,0}).Reading && !ReadWaterBudget(f,0),"bad data is not dry");
}
void diagnostics()
{
    Flow a(7,4,.5);
    for (int i=0;i<28;++i) {
        a.cells[i].bed=.01*(i%4);
        a.cells[i].water.h=i%7<3?.4:.01;
    }
    a.section=3;
    a.sources={{.037,.091,.2,.3,5}};
    auto b=a;
    RejectedStep snapshot;
    for (int tick=1;tick<=40;++tick) {
        const double end=tick*.01;
        while (a.time<end) require(a.Step(end),"forward");
        while (b.time<end) require(b.DiagnosticStep(end,snapshot,true) && snapshot.before.empty(),"reverse");
    }
    for (std::size_t i=0;i<a.cells.size();++i) {
        const auto u=a.cells[i].water,v=b.cells[i].water;
        require(std::abs(u.h-v.h)+std::abs(u.qx-v.qx)+std::abs(u.qy-v.qy)<1.e-11,"visit order");
    }
    Flow f(2,1,1);
    f.cells[0].water.h=.01;
    f.westFlux={{-1,0,0,true}};
    require(f.DiagnosticStep(.02,snapshot) && f.retries>0 && snapshot.failedCell==0 &&
            snapshot.before[0].water.h==.01 && snapshot.proposed[0].h<0 &&
            snapshot.outgoing==.02 && f.lost<snapshot.outgoing,"first failed proposal before retry");
    f.cells[1].water.h=-.001;
    require(!f.DiagnosticStep(1,snapshot) && snapshot.failedCell==1 && snapshot.dt==0 &&
            snapshot.proposed.empty(),"invalid input has no proposed transfers");
}
void clockTest()
{
    Flow slow(2,1,1), fast(2,1,.001);
    fast.cells[0].water.h=1;
    for (std::size_t i=1;i<=28800;++i)
        require(slow.Step(Wave::fixedTarget(i)) && Wave::onSchedule(slow),"fixed absolute clock");
    require(slow.time==72 && fast.Step(Wave::fixedTarget(1)) && !Wave::onSchedule(fast),
            "detect time step shortened by stability");
}
}
int main() {terrain();wall(false);wall(true);readings();diagnostics();clockTest();}
