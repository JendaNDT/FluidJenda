#include "Passage.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using Lab::Channel;
using Lab::Drive;
using Lab::Passage;
using Lab::Valley;

void require(bool ok,const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}

void thresholds()
{
    // At y=8, the southbound left wheels are on the eastern track.
    Channel c(4,Channel::Extent::Crossing);
    auto& f=c.field;
    require(f.nx==240 && f.ny==208 && c.top==6,"whole route in the domain");
    for (int k=0;k<4;++k) {
        auto& water=f.cells[(k<2?12:3)*f.nx+(k%2==0?119:112)].water;
        water.h=.20;
        Passage low,high;
        require(low.Start(c,0) && low.car.phase==Drive::Stopped && low.car.wheel==k &&
                low.last.water[k]==.20 && low.car.peakTime==0,"20 cm at each wheel");
        require(high.Start(c,1) && high.car.phase==Drive::Moving,"independent profiles");
        water.h=.30;
        Passage deep;
        require(deep.Start(c,1) && deep.car.phase==Drive::Stopped && deep.car.wheel==k,
                "30 cm at each wheel");
        water.h=0;
    }
    Passage bad,missing;
    require(!bad.Start(c,2),"reject bad profile");
    Channel crop(4);
    require(!missing.Start(crop,0),"outside the map cannot be dry");
    f.cells[12*f.nx+119].water.h=std::numeric_limits<double>::quiet_NaN();
    Passage invalid;
    require(!invalid.Start(c,0),"invalid sample cannot be dry");
}

void narrowPuddle()
{
    // One 25 cm puddle between the front wheel locations at 0 and 0.1 s.
    Valley v(4);
    Channel c(4,Channel::Extent::Crossing);
    for (auto* f:{&v.field,&c.field}) {
        const int index=f==&v.field?37*f->nx+263:13*f->nx+119;
        auto& cell=f->cells[index];
        cell.water.h=.23;
        cell.east=cell.north=f->cells[index-1].east=f->cells[index-f->nx].north=100;
    }
    Passage low,high;
    c.routes[1].closed=true;
    require(v.StartDrive(0,0) && low.Start(c,0) && high.Start(c,1) && high.closed,"same launch");
    require(v.Tick() && c.Tick(0,[&](const Channel& state){
        return low.Advance(state) && high.Advance(state);
    }),"substeps");
    require(low.car.phase==Drive::Stopped && low.car.wheel==0 && low.last.time<.1 &&
            low.car.y==v.drive.y && low.car.peakTime==v.drive.peakTime &&
            low.car.peak==v.drive.peak,"stop agrees with the live valley");
    require(high.car.phase==Drive::Moving && high.last.water[0]==0 &&
            high.maxima[0].water[0]==.23 && high.car.peakTime==low.last.time,
            "a closed route does not predetermine a journey");
}

void dryRun()
{
    Channel c(4,Channel::Extent::Crossing);
    c.tick=600;
    c.field.time=60;
    Passage p;
    require(p.Start(c,0) && !p.Start(c,0),"start exactly once");
    // Supply dry snapshots on a fixed clock without solving the dry field.
    for (;c.tick<720;++c.tick) {
        p.startY=p.car.y;
        for (int i=1;i<=25;++i) {
            c.field.time=i==25?(c.tick+1)*.1:c.tick*.1+i*.004;
            require(p.Advance(c),"read dry approach and exit");
        }
    }
    require(p.car.phase==Drive::Arrived && p.last.y==56 && p.last.time==72 &&
            p.trace.size()==121 && p.readings==3001 && p.car.peak==0,"last departure finishes");
}
}

int main()
{
    thresholds();
    narrowPuddle();
    dryRun();
    return 0;
}
