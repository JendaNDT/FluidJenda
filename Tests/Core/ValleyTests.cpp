#include "Valley.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
void require(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}
void advance(Lab::Valley& v, int ticks)
{
    for (int i=0;i<ticks;++i) {
        require(v.Tick(),"valley step");
        require(std::abs(v.field.Volume()+v.field.lost-v.field.added-v.initial)<1e-7,"volume");
    }
}
int replay(int fps, int resolution)
{
    Lab::Valley v(resolution);
    v.Pulse();
    int close=0, reopen=0;
    std::unique_ptr<Lab::Valley> waiting;
    for (int frame=1;frame<=55*fps;++frame) {
        const int target=frame*10/fps;
        while(v.tick<target) {
            advance(v,1);
            if (fps==30 && v.routes[0][0].clearFrom>=0 && !waiting) {
                waiting=Lab::Valley::Decode(v.Encode());
                require(waiting && waiting->routes[0][0].clearFrom==v.routes[0][0].clearFrom,
                        "restore reopening timer");
            }
            if (!close && v.routes[0][0].closed) close=v.tick;
            if (close && !reopen && !v.routes[0][0].closed) reopen=v.tick;
        }
    }
    std::cout << "dx " << v.field.dx << " fps " << fps << " close " << close*.1
              << " reopen " << reopen*.1 << " s\n";
    require(close>0 && reopen>close && v.discharge==0,"T07 gate and recovery");
    if (fps==30) {
        require(waiting!=nullptr,"hysteresis entered");
        while (waiting->routes[0][0].closed && waiting->tick<=reopen) advance(*waiting,1);
        require(waiting->tick==reopen && !waiting->routes[0][0].closed,"reopened at same tick");
    }
    return close;
}
void compare(Lab::Valley& v,Lab::Valley& other)
{
    require(v.Encode()==other.Encode() && v.ford==other.ford && v.bypass==other.bypass &&
            v.gaugeA==other.gaugeA,"T09 state including all cells");
    for (std::size_t i=0;i<v.field.cells.size();++i)
        require(v.field.cells[i].bed==other.field.cells[i].bed &&
                v.field.cells[i].east==other.field.cells[i].east,"T09 map and breach");
}
void fineGrid()
{
    Lab::Valley v(4);
    auto& f=v.field;
    require(f.nx==512 && f.ny==256 && f.dx==.25 && f.section==144,"25 cm geometry");
    require(v.SetRoad(120,true),"25 cm culvert");
    v.Pulse();
    advance(v,2);
    auto loaded=Lab::Valley::Decode(v.Encode());
    require(loaded && loaded->field.nx==512 && loaded->closeAt==200 && loaded->culvert,
            "25 cm checkpoint geometry");
    compare(v,*loaded);
    advance(v,1);
    advance(*loaded,1);
    compare(v,*loaded);

    // One isolated cell between the front wheel's y=9.2 and y=9.6 samples.
    // The finer grid must not allow the car to jump over it.
    const int cell=37*f.nx+263;
    auto& puddle=f.cells[cell];
    puddle.water.h=.31;
    v.initial+=.31*f.dx*f.dx;
    puddle.east=puddle.north=f.cells[cell-1].east=f.cells[cell-f.nx].north=100;
    require(v.StartDrive(0,0) && v.drive.phase==Lab::Drive::Moving,"fine dry start");
    advance(v,1);
    require(v.drive.phase==Lab::Drive::Stopped && v.drive.wheel==0 &&
            v.drive.y<8.4 && v.drive.peakTime<f.time,"25 cm wheel substep");
}
void orifice()
{
    for (int direction:{-1,1}) {
        Lab::Valley v;
        auto& f=v.field;
        f.openEast=false;
        for (int row=0;row<f.ny;++row) for (int i=0;i<f.nx;++i) {
            auto& c=f.cells[row*f.nx+i];
            c.bed=0;
            c.water.h=((i<f.section)==(direction>0))?.15:.05;
        }
        v.initial=f.Volume();
        v.Open(.10);
        advance(v,1);
        // Flat pools at rest. The 0.1 s step is short enough that neither
        // supply nor head limits the nominal 6 m by 0.085 m opening.
        const double expected=direction*.62*6.*.085*std::sqrt(2.*9.81*.10);
        require(f.steps==1 && std::abs(v.discharge-expected)<1.e-12,"orifice both directions");
        require(std::abs(f.crossed-.1*expected)<1.e-12,"integrated orifice volume");
    }
}
void resume(bool breach)
{
    Lab::Valley v;
    advance(v,20);
    require(v.ford==0 && v.field.crossed==0,"closed dam");
    if (breach) {
        v.Breach();
        advance(v,15);
    } else {
        require(v.SetRoad(60,true),"road");
        v.Ramp(1);
        require(v.StartDrive(0,0),"start drive");
        advance(v,5);
        require(std::abs(v.gate-.25)<1e-12,"moving gate");
    }
    const auto bytes=v.Encode();
    auto loaded=Lab::Valley::Decode(bytes);
    require(loaded!=nullptr,"decode");
    compare(v,*loaded);
    for (int ticks:{1,219,380}) {
        advance(v,ticks);
        advance(*loaded,ticks);
        compare(v,*loaded);
        if (breach && ticks==219)
            require(v.routes[0][0].closed && v.routes[0][1].closed,"both crossings flooded");
    }
    if (!breach) require(v.pipeVolume>0 && v.pipeFlow>0,"culvert flow");
    auto bad=bytes;
    bad[bad.size()/2]^=1;
    require(!Lab::Valley::Decode(bad),"damaged data");
    bad.pop_back();
    require(!Lab::Valley::Decode(bad) && !Lab::Valley::Decode({}),"truncated data");
    v.field.cells[0].water.h=-1;
    require(!Lab::Valley::Decode(v.Encode()),"negative depth with valid checksum");
}
void road()
{
    Lab::Valley v;
    require(!v.SetRoad(10,false) && !v.SetRoad(0,true),"invalid road");
    require(v.SetRoad(120,true),"embankment");
    auto& f=v.field;
    f.cells[36*f.nx+67].water.h=1;
    v.initial+=1;
    advance(v,1);
    require(v.pipeFlow<0 && v.pipeVolume<0,"culvert backflow");
    const auto volume=f.Volume();
    require(v.SetRoad(-30,false) && v.pipeFlow==0 && f.Volume()==volume,"lower wet road");
    require(v.SetRoad(60,false) && f.Volume()==volume,"raise wet road");
    Lab::Valley low,high;
    for (auto* p:{&low,&high}) {
        p->field.cells[9*p->field.nx+64].water.h=.23;
        p->initial+=.23;
        require(p->StartDrive(0,p==&high?1:0),"two profiles");
    }
    require(low.drive.phase==Lab::Drive::Stopped && low.drive.wheel==1,"right front blocked");
    require(high.drive.phase==Lab::Drive::Moving && !high.StartDrive(1,1),"high passes, no restart");
    require(low.StartDrive(1,0),"start bypass");
    advance(low,120);
    require(low.drive.phase==Lab::Drive::Arrived && low.drive.y==56,"12 second drive");
    Lab::Closure c;
    c.Update(.2,.2,0);
    c.Update(.16,.2,1);
    c.Update(.19,.2,2);
    c.Update(.16,.2,3);
    c.Update(.16,.2,4.9);
    require(c.closed && c.clearFrom==3,"reset hysteresis");
    c.Update(.16,.2,5);
    require(!c.closed,"2 seconds below limit");
}
}

int main()
{
    orifice();
    fineGrid();
    road();
    resume(true);
    resume(false);
    const int t=replay(30,1);
    require(replay(60,1)==t && replay(120,1)==t,"T13");
    replay(60,2);
}
