#include "Valley.h"
#include <algorithm>
#include <cmath>

namespace Lab
{
void Closure::Update(double depth, double limit, double time)
{
    if (depth >= limit) closed=true;
    if (!closed || depth >= limit-.03) clearFrom=-1;
    else if (clearFrom<0) clearFrom=time;
    else if (time-clearFrom >= 2.-1e-10) { closed=false; clearFrom=-1; }
}

namespace
{
double RiverBed(double x, double y)
{
    const double along=x-36;
    const double offset=std::abs(y-32-7*std::sin(along*.084));
    const double bank=std::max(0.,offset-3.5);
    return -.018*along+.010*offset+.11*bank+.025*bank*bank;
}

// Positive discharge from left to right. Return signed volume transferred in this step.
double Outlet(FluidJenda::Cell& l, FluidJenda::Cell& r, double width, double height,
              double dt, double area, double invert)
{
    const double levelL=std::max(invert,l.bed+l.water.h);
    const double levelR=std::max(invert,r.bed+r.water.h);
    const double head=levelL-levelR;
    auto& a=head>=0?l.water:r.water;
    auto& b=head>=0?r.water:l.water;
    if (a.h<=0 || head==0) return 0;
    const double available=std::min(a.h,std::max(levelL,levelR)-invert);
    const double aperture=std::min(height,available);
    const double q=.62*aperture*width*std::sqrt(2*9.81*std::abs(head));
    // Do not drain below the inlet or invert the head in one step.
    const double h=std::min({available,q*dt/area,.5*std::abs(head)});
    const double keep=(a.h-h)/a.h;
    a.h-=h;
    a.qx*=keep;
    a.qy*=keep;
    b.h+=h;
    return (head>=0?1:-1)*h*area;
}
}

// Keep world extents and all control coordinates identical at each resolution.
Valley::Valley(int resolution)
    : field(Width*(Supports(resolution)?resolution:1),
            Height*(Supports(resolution)?resolution:1),
            1./(Supports(resolution)?resolution:1))
{
    auto& f=field;
    f.roughness=.024;
    f.dry=1.e-6;
    f.openEast=true;
    f.section=static_cast<int>(36/f.dx);
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
        const double x=(i+.5)*f.dx, y=(j+.5)*f.dx;
        auto& c=f.cells[j*f.nx+i];
        if (x<36) {
            const double radius=std::hypot((x-19)/22,(y-32-2*std::sin(x*.18))/25);
            c.bed=std::max(0.,(radius-.55)*6.);
            // Level sill leading to the dam.
            if (x>20) c.bed=std::min(c.bed,std::max(0.,std::abs(y-32)-6.)*.55);
            c.water.h=std::max(0.,2.4-c.bed);
            if (i==f.section-1) c.east=3.0;
        } else {
            c.bed=RiverBed(x,y);
        }
    }
    initial=f.Volume();
    Measure();
}

void Valley::Open(double fraction)
{
    if (breachStart<0 && std::isfinite(fraction)) {
        gate=target=std::clamp(fraction,0.,1.);
        closeAt=0;
    }
}

void Valley::Ramp(double fraction)
{
    if (breachStart<0 && std::isfinite(fraction)) {
        target=std::clamp(fraction,0.,1.);
        closeAt=0;
    }
}

void Valley::Pulse()
{
    if (breachStart<0) {
        Open(1);
        closeAt=tick+200;
    }
}

void Valley::Breach()
{
    if (breachStart<0) {
        Open(0);
        breachStart=field.time;
    }
}

bool Valley::SetRoad(int heightCm, bool withCulvert)
{
    if ((heightCm!=-30 && heightCm!=0 && heightCm!=60 && heightCm!=120) ||
        (withCulvert && heightCm<60)) return false;
    auto& f=field;
    std::vector<FluidJenda::BedEdit> edits;
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
        const double x=(i+.5)*f.dx,y=(j+.5)*f.dx;
        if (x>=63 && x<67 && y>=16 && y<54)
            edits.push_back({static_cast<std::size_t>(j*f.nx+i),RiverBed(x,y)+heightCm*.01});
    }
    if (!f.EditTerrain(edits,0)) return false;
    roadCm=heightCm;
    culvert=withCulvert;
    pipeFlow=0;
    Measure();
    return true;
}

double Valley::Depth(double x,double y) const
{
    const auto& f=field;
    return f.cells[static_cast<int>(y/f.dx)*f.nx+static_cast<int>(x/f.dx)].water.h;
}

bool Valley::StartDrive(int route,int profile)
{
    if (drive.phase==Drive::Moving || route<0 || route>1 || profile<0 || profile>1) return false;
    drive={Drive::Moving,route,profile,8,0,field.time,0};
    CheckWheels();
    return true;
}

void Valley::CheckWheels()
{
    if (drive.phase!=Drive::Moving) return;
    const double x=drive.route?102:65;
    // Travelling south (+y), the driver's left is east (+x).
    for (int k=0;k<4;++k) {
        const double h=Depth(x+(k%2==0?.8:-.8),drive.y+(k<2?1.2:-1.2))-(drive.route?.65:0);
        if (h>drive.peak) {
            drive.peak=h;
            drive.peakTime=field.time;
            drive.wheel=k;
        }
    }
    if (drive.peak>=(drive.profile?.30:.20)) drive.phase=Drive::Stopped;
    else if (drive.y>=56) drive.phase=Drive::Arrived;
}

void Valley::Measure()
{
    const auto& f=field;
    gaugeA=Depth(19,32);
    ford=bypass=0;
    // Two wheel tracks across each road. The bypass runs over a raised deck.
    for (double y=6.;y<58;y+=f.dx) for (double offset:{-.8,.8}) {
        ford=std::max(ford,Depth(65+offset,y));
        bypass=std::max(bypass,Depth(102+offset,y)-.65);
    }
    for (int p=0;p<2;++p) {
        const double limit=p==0?.20:.30;
        routes[p][0].Update(ford,limit,f.time);
        routes[p][1].Update(bypass,limit,f.time);
    }
}

void Valley::MoveWater(double dt)
{
    auto& f=field;
    const double area=f.dx*f.dx;
    if (gate>0) for (int j=0;j<f.ny;++j) {
        if (std::abs((j+.5)*f.dx-32)>3) continue;
        const int idx=j*f.nx+f.section-1;
        f.crossed+=Outlet(f.cells[idx],f.cells[idx+1],f.dx,gate*.85,dt,area,0);
    }
    // The opening beneath the raised road has its own cross section. Surface
    // overtopping stays in the grid. Port pairs span 3 m at every resolution.
    if (culvert) for (int j=0;j<f.ny;++j) {
        const double y=(j+.5)*f.dx;
        if (y<35 || y>=38) continue;
        auto& l=f.cells[j*f.nx+static_cast<int>(63/f.dx)-1];
        auto& r=f.cells[j*f.nx+static_cast<int>(67/f.dx)];
        pipeVolume+=Outlet(l,r,f.dx,.40,dt,area,std::max(l.bed,r.bed));
    }
}

void Valley::UpdateBreach()
{
    if (breachStart<0) return;
    auto& f=field;
    const double progress=std::min(1.,(f.time-breachStart)/4);
    for (int j=0;j<f.ny;++j) {
        auto& left=f.cells[j*f.nx+f.section-1];
        if (std::abs((j+.5)*f.dx-32)<=1+5*progress) left.east=3.*(1-progress);
    }
}

bool Valley::Tick()
{
    auto& f=field;
    const double end=(tick+1)*.1;
    const double before=f.crossed, pipeBefore=pipeVolume;
    const double start=f.time, opening=gate, startY=drive.y;
    while (f.time<end) {
        const double old=f.time;
        UpdateBreach();
        if (!f.Step(end)) return false;
        const double change=.5*(f.time-start);
        gate=opening+std::clamp(target-opening,-change,change);
        if (std::abs(gate-target)<1.e-12) gate=target;
        MoveWater(f.time-old);
        // The car travels 0.4 m per tick. On the 25 cm grid also sample
        // inside the tick without changing the water solver's time step.
        if (drive.phase==Drive::Moving && (f.dx<.4 || f.time==end)) {
            const double goal=std::min(56.,startY+(f.time==end?.4:4.*(f.time-start)));
            while (drive.phase==Drive::Moving && drive.y<goal) {
                drive.y=std::min(goal,drive.y+f.dx);
                if (drive.y>56.-1.e-9) drive.y=56.;
                CheckWheels();
            }
        }
    }
    ++tick;
    UpdateBreach();
    if (closeAt && tick>=closeAt) Open(0);
    discharge=(f.crossed-before)/.1;
    pipeFlow=(pipeVolume-pipeBefore)/.1;
    Measure();
    return true;
}
}
