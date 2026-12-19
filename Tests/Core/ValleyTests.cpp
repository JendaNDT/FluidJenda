#include "Channel.h"
#include "ValleyClock.h"
#include <string_view>
#include <limits>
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
void channel()
{
    Lab::Channel invalid(0);
    require(!invalid.Tick(1.),"invalid channel size");
    Lab::Channel fine(8);
    auto& f=fine.field;
    require(f.nx==480 && f.ny==256 && f.section==232 && f.dx==.125,"12.5 cm footprint");
    require(!fine.Tick(-1) && !fine.Tick(std::numeric_limits<double>::quiet_NaN())
            && fine.tick==0 && f.time==0,"reject bad input");
    require(!f.Step(.1,-1) && !f.Step(.1,std::numeric_limits<double>::infinity()),
            "invalid signal speed");
    require(fine.Tick(15) && std::abs(f.added-1.5)<1e-10 && f.sources.size()==48,
            "12.5 cm inlet and integrated flow");
    require(f.sources.front().cell==104*f.nx && f.sources.back().cell==151*f.nx,
            "inlet world coordinates");
    require(fine.Tick(0) && f.sources.empty() && fine.BankDepth()==0 &&
            std::abs(f.Volume()-1.5)<1e-9 && fine.ford==0,"local budget after shutoff");

    Lab::Channel crop(2);
    Lab::Valley full(2);
    auto& a=crop.field;
    auto& b=full.field;
    for (int j=0;j<a.ny;++j) for (int i=0;i<a.nx;++i)
        require(a.cells[j*a.nx+i].bed==b.cells[(j+32)*b.nx+i+72].bed,"aligned terrain");
    for (int t=0;t<3;++t) {
        const double q=t==1?10:0;
        require(crop.Tick(q) && Lab::SetInflow(b,b.section,0,t,q) && full.Tick(),
                "matched forcing");
        require(a.steps==b.steps && a.added==b.added,"retained CFL and volume");
    }
    for (int j=0;j<a.ny;++j) for (int i=0;i<a.nx;++i)
        require(std::abs(a.cells[j*a.nx+i].water.h-b.cells[(j+32)*b.nx+i+72].water.h)<1e-12,
                "same downstream wave");
    // A wet wheel track outside the centre line must still close the low route.
    const int cell=42*a.nx+56;
    a.cells[cell].water.h=.23;
    a.cells[cell].east=a.cells[cell].north=a.cells[cell-1].east=a.cells[cell-a.nx].north=100;
    require(crop.Tick(0) && crop.routes[0].closed && !crop.routes[1].closed,"local wheel tracks");
}
void inheritedBed()
{
    using Lab::Channel;
    for (auto extent:{Channel::Extent::Local,Channel::Extent::Extended}) {
        Channel coarse(4,extent),fine(8,extent,Channel::Bed::Parent25);
        auto& f=fine.field;
        const auto& c=coarse.field;
        require(f.nx==2*c.nx && f.ny==2*c.ny && fine.top==coarse.top,"parent alignment");
        for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i)
            require(f.cells[j*f.nx+i].bed==c.cells[(j/2)*c.nx+i/2].bed,"inherited bed");
        // The two tracks intersect parent columns 112 and 119.
        f.cells[30*f.nx+224].water.h=.8;
        f.cells[30*f.nx+226].water.h=2;
        require(fine.BlockDepth()==.2,"average on 25 cm footprint only");
        f.cells[31*f.nx+239].water.h=1.;
        require(fine.BlockDepth()==.25,"maximum of both aligned tracks");
    }
    Channel control(8,Channel::Extent::Local,Channel::Bed::Parent25,
                    Channel::Timing::Fixed4ms,Channel::Inlet::Width25);
    auto& f=control.field;
    require(!Lab::SetInflow(f,f.nx-1,control.top,0,10,2) &&
            !Lab::SetInflow(f,0,control.top,0,10,0),"reject invalid inlet width");
    require(control.Tick(12) && f.sources.size()==96 && f.steps==25 && f.time==.1,
            "fixed first interval and wide inlet");
    for (const auto& source:f.sources)
        require(source.cell%f.nx<2 && source.first==.125 && source.last==.125,"source density");
    require(control.Tick(0) && f.steps==50 && f.time==.2 &&
            std::abs(f.Volume()-1.2)<1e-10,"fixed second interval and budget");
    f.cells[0].water.h=100.;
    require(!control.Tick(0),"fixed control must reject CFL shortening");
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
void refinedGrid()
{
    Lab::Valley v(8);
    auto& f=v.field;
    require(f.nx==1024 && f.ny==512 && f.dx==.125 && f.section==288 &&
            f.cells.size()==524288,"12.5 cm full valley footprint");
    v.Pulse();
    advance(v,1);
    const auto bytes=v.Encode();
    require(!Lab::Valley::Decode(bytes,4),"reject oversized phone scene");
    auto restored=Lab::Valley::Decode(bytes);
    require(restored && restored->field.dx==.125 && restored->closeAt==200,
            "12.5 cm native checkpoint");
    advance(v,1);
    advance(*restored,1);
    compare(v,*restored);

    // One 12.5 cm cell between consecutive 0.1 s positions of the front left wheel.
    const int cell=74*f.nx+526;
    auto& puddle=f.cells[cell];
    puddle.water.h=.31;
    v.initial+=.31*f.dx*f.dx;
    puddle.east=puddle.north=f.cells[cell-1].east=f.cells[cell-f.nx].north=100;
    require(v.StartDrive(0,0) && v.drive.phase==Lab::Drive::Moving,"12.5 cm dry start");
    advance(v,1);
    require(v.drive.phase==Lab::Drive::Stopped && v.drive.wheel==0 &&
            v.drive.y<8.4 && v.drive.peakTime<f.time,"12.5 cm wheel substep");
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
    Lab::Drive invalid{Lab::Drive::Moving,0,0,std::numeric_limits<double>::quiet_NaN()};
    require(!v.CheckWheels(invalid),"invalid departure position");
    Lab::Valley low,high;
    low.field.cells[9*low.field.nx+64].water.h=std::numeric_limits<double>::quiet_NaN();
    require(!low.StartDrive(0,0) && low.drive.phase==Lab::Drive::Idle,"invalid water at departure");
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

void atomicTick()
{
    Lab::Valley start(2);
    require(start.SetRoad(60,true) && start.StartDrive(0,0),"rollback setup");
    start.field.cells[72*start.field.nx+134].water.h=1;
    start.initial+=.25;
    start.Ramp(1);
    auto control=start;
    int total=0;
    require(control.Tick([&](const auto&){++total;return true;}) && total>=3,"substeps");
    require(control.pipeVolume<0 && control.drive.y>start.drive.y && control.gate>0,"moving controls");
    auto partial=start;
    int observed=0;
    using Decision=Lab::Valley::Observation;
    using Result=Lab::Valley::TickResult;
    require(partial.TickObserved([&](const auto&){++observed;return Decision::StopSampling;})
            ==Result::Accepted && observed==1 && partial.Encode()==control.Encode(),"stop only sampling");
    for (int fail:{1,total/2,total}) {
        auto v=start;
        const auto* originalCells=v.field.cells.data();
        int calls=0;
        require(!v.Tick([&](const auto& f){
            require(&f==&v.field && f.time>0,"observer sees live substep");
            return ++calls!=fail;
        }),"observer rejection");
        require(calls==fail && originalCells==v.field.cells.data() && v.Encode()==start.Encode() && v.field.time==0 &&
                v.field.lastDt==0 && !v.field.evaluations && v.gaugeA==start.gaugeA &&
                v.ford==start.ford && v.bypass==start.bypass,"entire tick rolled back");
        require(v.Tick() && v.Encode()==control.Encode(),"same retry");
    }
    Lab::Valley dam;
    dam.Breach();
    const int bank=32*dam.field.nx+dam.field.section-1;
    require(!dam.Tick([](const auto& f){return f.time<.1;}) &&
            dam.field.cells[bank].east==3 && dam.field.time==0,"restore dam geometry");
    auto failure=start;
    auto& grid=failure.field;
    grid.sectionFlux.resize(grid.ny);
    grid.sectionFlux.front().volume=9;
    grid.westGhost.resize(grid.ny);
    grid.westGhost.front().water.h=.01;
    // A large but finite source turns on after two committed CFL substeps.
    // Its next stable dt cannot advance the clock in double precision.
    grid.sources.push_back({.04,.08,1.e70,1.e70,5});
    const auto before=failure.Encode();
    int tentative=0;
    require(failure.TickObserved([&](const auto&){++tentative;return Decision::Continue;})
            ==Result::FlowFailed && tentative>=2,"late solver failure");
    require(failure.Encode()==before && grid.time==0 && grid.WestExchange().empty() &&
            grid.sectionFlux.front().volume==9 && !grid.evaluations,"no published transfers");
    grid.sources.clear();
    grid.sectionFlux.clear();
    grid.westGhost.clear();
    require(failure.Tick() && failure.Encode()==control.Encode(),"recovery after failed solver");
    Lab::Valley broken;
    broken.Pulse();
    broken.drive.phase=Lab::Drive::Moving;
    broken.drive.route=3;
    const auto original=broken.Encode();
    Lab::ValleyClock clock{.1,true};
    require(!clock.Frame(broken,0) && clock.pending==.1 && broken.Encode()==original &&
            broken.field.time==0,"failed drive retains clock debt");
    broken.drive={};
    Lab::Valley good;
    good.Pulse();
    require(clock.Frame(broken,0) && !clock.pending && good.Tick() &&
            broken.Encode()==good.Encode(),"pending tick consumed once");
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="AtomicTick") {atomicTick();return 0;}
    if (argc!=1) return 2;
    orifice();
    channel();
    inheritedBed();
    fineGrid();
    refinedGrid();
    road();
    resume(true);
    resume(false);
    const int t=replay(30,1);
    require(replay(60,1)==t && replay(120,1)==t,"T13");
    replay(60,2);
}
