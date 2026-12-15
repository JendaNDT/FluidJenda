#include "Profiles.h"
#include "UniformValley.h"
#include <cstdlib>
#include <iostream>

namespace
{
using namespace Wave;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << "FAIL " << why << '\n'; std::exit(1);}
}

void geometry()
{
    UniformValley scene;
    const auto& parent=scene.parent.field;
    auto& f=scene.field;
    require(f.nx==1024 && f.ny==512 && f.dx==.125 && f.section==288 && f.openEast &&
            f.dry==parent.dry && f.roughness==parent.roughness && f.westFlux.empty() &&
            f.westGhost.empty() && f.sources.empty(),"full map without prescribed inflow");
    require(std::abs(f.Volume()-scene.parent.initial)<1.e-7,"initial storage");
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
        const auto& child=f.cells[j*f.nx+i];
        const auto& base=parent.cells[(j/2)*parent.nx+i/2];
        require(child.bed==base.bed && child.water.h==base.water.h &&
                child.water.qx==base.water.qx && child.water.qy==base.water.qy &&
                child.solid==base.solid,"identical bathymetry and water including reservoir");
        require(child.east==(i==287?3:FluidJenda::Cell{}.east) &&
                child.north==FluidJenda::Cell{}.north,"one crest without interior barriers");
    }
    // Compare every segment just before and at each expansion event.
    for (int k=0;k<40;++k) {
        const double event=(.125+.25*k)*.8;
        if (event>=4.) break;
        for (const double time:{event-1.e-8,event,event+1.e-8}) {
            f.time=time;
            scene.updateBreach();
            for (int j=0;j<f.ny;++j) {
                const double y=(j/2+.5)*.25;
                const double expected=std::abs(y-32)<=1+5*(time/4)?3*(1-time/4):3.;
                require(f.cells[j*f.nx+287].east==expected,"crest follows parent width");
            }
        }
    }
    f.time=72;
    scene.updateBreach();
    for (int j=0;j<f.ny;++j)
        require(f.cells[j*f.nx+287].east==(j>=208 && j<304?0:3),"12 m final opening");
}

void locations()
{
    UniformValley scene;
    auto& f=scene.field;
    Profiles full(8,West,true),cut(8);
    require(!cut.sample(f) && full.sample(f) && full.rates.size()==127,"whole-domain cross sections");
    // Deposit 1 m³ in the front-right patch. Flow in the reservoir may not
    // enter any downstream budget a second time.
    f.cells[186*f.nx+808].water.h=64;
    std::fill(full.rates.begin(),full.rates.end(),0.);
    full.rates[0]=100;
    for (int x=36;x<=101;++x) full.rates[x-1]=1;
    require(full.accept(1.) && !full.accept(1.),"integrate the recorded cuts once");
    std::ostringstream data;
    require(full.snapshot(f,0,1,data),"no reservoir bias in downstream storage");
    Bypass::Strip strip;
    require(strip.Capture(f) && strip.Read(20,2340)[2]==16,"wheel patch at x=101");
    std::istringstream input(data.str());
    for (int m=West;m<128;++m) {
        int tick,x;
        double y,in,out,volume,area,lower,centre,upper;
        require(row(input,tick,x,y,in,out,volume,area,lower,centre,upper) && x==m,"profile alignment");
        require(lower==(m==101?16:0) && volume==(m==101?1:0),"same patch at all resolutions");
    }
}
}
int main()
{
    geometry();
    locations();
}
