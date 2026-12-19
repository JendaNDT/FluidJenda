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

double RiverBed(double x, double y)
{
    const double along=x-36;
    const double offset=std::abs(y-32-7*std::sin(along*.084));
    const double bank=std::max(0.,offset-3.5);
    return -.018*along+.010*offset+.11*bank+.025*bank*bank;
}

namespace
{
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
    Drive car{Drive::Moving,route,profile,Drive::Start,0,field.time,0};
    if (!CheckWheels(car)) return false;
    drive=car;
    return true;
}

void Drive::Observe(const Depths& h,double time)
{
    if (phase!=Moving) return;
    for (int k=0;k<4;++k) {
        if (h[k]>peak) {
            peak=h[k];
            peakTime=time;
            wheel=k;
        }
    }
    if (peak>=Limit()) phase=Stopped;
    else if (y>=Finish) phase=Arrived;
}

bool Valley::CheckWheels(Drive& car) const
{
    if (car.phase!=Drive::Moving || car.route<0 || car.route>1 || car.profile<0 || car.profile>1 ||
        !(car.y>=Drive::Start && car.y<=Drive::Finish)) return false;
    Drive::Depths h;
    for (int k=0;k<4;++k) {
        const double depth=Depth(car.WheelX(k),car.WheelY(k));
        if (!std::isfinite(depth) || depth<0) return false;
        h[k]=std::max(0.,depth-(car.route?.65:0));
    }
    car.Observe(h,field.time);
    return true;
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

void Valley::MoveWater(double dt,double opening,double& pipeTotal)
{
    auto& f=field;
    const double area=f.dx*f.dx;
    if (opening>0) for (int j=0;j<f.ny;++j) {
        if (std::abs((j+.5)*f.dx-32)>3) continue;
        const int idx=j*f.nx+f.section-1;
        f.crossed+=Outlet(f.cells[idx],f.cells[idx+1],f.dx,opening*.85,dt,area,0);
    }
    // The opening beneath the raised road has its own cross section. Surface
    // overtopping stays in the grid. Port pairs span 3 m at every resolution.
    if (culvert) for (int j=0;j<f.ny;++j) {
        const double y=(j+.5)*f.dx;
        if (y<35 || y>=38) continue;
        auto& l=f.cells[j*f.nx+static_cast<int>(63/f.dx)-1];
        auto& r=f.cells[j*f.nx+static_cast<int>(67/f.dx)];
        pipeTotal+=Outlet(l,r,f.dx,.40,dt,area,std::max(l.bed,r.bed));
    }
}

void Valley::UpdateBreach()
{
    if (breachStart>=0) ApplyBreach(field,field.time-breachStart);
}

void ApplyBreach(FluidJenda::Flow& f,double elapsed)
{
    if (f.section<=0 || f.section>=f.nx || !(elapsed>=0)) return;
    const double progress=std::min(1.,elapsed/4);
    for (int j=0;j<f.ny;++j) {
        auto& left=f.cells[j*f.nx+f.section-1];
        if (std::abs((j+.5)*f.dx-32)<=1+5*progress) left.east=3.*(1-progress);
    }
}

bool Valley::Tick(const Observer& observe)
{
    if (!observe) return TickObserved({})==TickResult::Accepted;
    return TickObserved([&](const FluidJenda::Flow& f){
        return observe(f)?Observation::Continue:Observation::Reject;
    })==TickResult::Accepted;
}

Valley::TickResult Valley::TickObserved(const StepObserver& observe)
{
    auto& f=field;
    FluidJenda::Flow::StepGuard transaction(f);
    auto car=drive;
    double nextGate=gate,pipeTotal=pipeVolume;
    bool sampling=bool(observe);
    const double end=(tick+1)*.1;
    const double before=f.crossed, pipeBefore=pipeVolume;
    const double start=f.time, opening=gate, startY=drive.y;
    while (f.time<end) {
        const double old=f.time;
        UpdateBreach();
        if (!f.Step(end)) return TickResult::FlowFailed;
        const double change=.5*(f.time-start);
        nextGate=opening+std::clamp(target-opening,-change,change);
        if (std::abs(nextGate-target)<1.e-12) nextGate=target;
        MoveWater(f.time-old,nextGate,pipeTotal);
        if (sampling) {
            const auto action=observe(f);
            if (action==Observation::Reject) return TickResult::ObserverRejected;
            sampling=action==Observation::Continue;
        }
        if (!car.Advance(startY,start,end,f.time,f.dx,[&]() { return CheckWheels(car); }))
            return TickResult::DriveFailed;
    }
    transaction.Commit();
    drive=car;
    gate=nextGate;
    pipeVolume=pipeTotal;
    ++tick;
    UpdateBreach();
    if (closeAt && tick>=closeAt) Open(0);
    discharge=(f.crossed-before)/.1;
    pipeFlow=(pipeVolume-pipeBefore)/.1;
    Measure();
    return TickResult::Accepted;
}
}
