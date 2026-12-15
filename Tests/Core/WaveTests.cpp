#include "WaveReplay.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using namespace Wave;
void require(bool ok,const char* message)
{
    if (!ok) {std::cerr << "FAIL " << message << '\n'; std::exit(1);}
}
bool near(double x,double expected) {return std::abs(x-expected)<1e-12;}

void split(double crest)
{
    Flow full(2,1,.25),cut(1,1,.25);
    full.section=1;
    full.sectionFlux.resize(1);
    full.cells[0].water={1,.5,-.4};
    full.cells[0].east=crest;
    cut.cells[0].water=full.cells[1].water={.4,0,0};
    require(full.Step(.001),"section step");
    auto q=full.sectionFlux[0];
    require(q.active==(crest<1),"crest closure");
    require(near(q.volume*.25*.001,full.crossed),"recorded discharge");
    if (q.active) require(q.normal>0 && q.tangent<0,"pressure and signed transverse transport");
    cut.westFlux={q};
    require(cut.Step(.001),"cut step");
    const auto a=full.cells[1].water,b=cut.cells[0].water;
    require(near(a.h,b.h) && near(a.qx,b.qx) && near(a.qy,b.qy),"receiving cell including sill");
    require(near(cut.added,full.crossed) && cut.lost==0 && cut.lastDt==.001,"budget");
}

void guards()
{
    Flow f(2,1,1);
    f.sectionFlux.resize(1);
    require(!f.Step(.1) && !f.StepMuscl(.1),"unconfigured section");
    f.sectionFlux.clear();
    f.westFlux.resize(2);
    require(!f.Step(.1) && !f.StepMuscl(.1),"bad row count");
    f.westFlux={{1,1,std::numeric_limits<double>::quiet_NaN(),true}};
    require(!f.Step(.1),"nonfinite boundary");
    f.westFlux[0].tangent=0;
    f.cells[0].solid=true;
    require(!f.Step(.1),"solid inflow");
    f.cells[0].solid=false;
    f.westFlux[0].volume=-1;
    require(!f.Step(.1) && f.time==0 && f.Volume()==0 && f.lost==0 && f.lastDt==0,"dry outflow");
    Flow g(1,1,1);
    g.cells[0].water.h=.075;
    g.westFlux=f.westFlux;
    require(g.Step(.1) && g.retries==1 && g.lastDt==.05 && near(g.Volume(),.025)
            && near(g.lost,.05) && g.added==0,"only accepted step billed");
}

void boundary()
{
    Interval interval;
    std::istringstream steps("1,0.5,0.5,2,0.625,0\n");
    std::istringstream faces("1,104,2,1,-1\n1,105,3,1,1\n");
    require(interval.read(steps,faces,1,0),"read two faces");
    Flow fine(1,Rows*2,.125);
    interval.impose(fine);
    require(!fine.westFlux[207].active && fine.westFlux[208].volume==2 &&
            fine.westFlux[209].volume==2 && fine.westFlux[210].volume==3,"split rates");
    Audit a;
    fine.lastDt=.125;
    for (int i=0;i<4;++i) a.accept(fine);
    require(a.check(interval) && a.actual.x==.25 && a.actual.y==0,"four substeps");
    Audit b;
    std::swap(fine.westFlux[209].tangent,fine.westFlux[210].tangent);
    fine.lastDt=.5;
    b.accept(fine);
    require(b.actual.y==0 && !b.check(interval),"no cancellation across lanes");
    for (auto line:{"1,104,2,1,-1\n1,104,3,1,1","1,103,2,1,-1","2,104,2,1,-1","1,104,2,1,nan"}) {
        std::istringstream s("1,0.5,0.5,2,0.625,0"),bad(line);
        require(!interval.read(s,bad,1,0),"reject broken flux record");
    }
}

void geometry()
{
    Flow coarse(Width*4,Height*4,.25),fine(Width*8,Height*8,.125);
    require(channel(coarse,4) && channel(fine,8) && !channel(fine,4),"domain");
    for (int j=0;j<fine.ny;++j) for (int i=0;i<fine.nx;++i)
        require(fine.cells[j*fine.nx+i].bed==coarse.cells[j/2*coarse.nx+i/2].bed,"equal bed");
    Bypass::Strip strip;
    coarse.cells[93*coarse.nx+(101-West)*4].water.h=.88;
    require(!strip.Capture(coarse) && strip.Capture(coarse,West) &&
            strip.Read(20,2338)[2]==.88,"wheel in world coordinates");
}
}

int main()
{
    split(0);
    split(.2);
    split(1);
    guards();
    boundary();
    geometry();
}
