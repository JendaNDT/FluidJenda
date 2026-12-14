#include "Channel.h"
#include <algorithm>
#include <cmath>

namespace Lab
{
bool RecordPulse(Hydrograph& rates)
{
    Valley source(4);
    source.Pulse();
    for (auto& q:rates) {
        if (!source.Tick() || !(source.discharge>0)) return false;
        q=source.discharge;
    }
    return true;
}

bool SetInflow(FluidJenda::Flow& f, int column, int top, int tick, double rate, int columns)
{
    if (!std::isfinite(rate) || rate<0 || tick<0 || tick>=100000000 ||
        column<0 || columns<1 || columns>f.nx || column>f.nx-columns || top<0 || top>29 ||
        (f.dx!=1. && f.dx!=.5 && f.dx!=.25 && f.dx!=.125)) return false;
    const int res=static_cast<int>(1./f.dx);
    const int begin=(29-top)*res, end=(35-top)*res;
    if (end>f.ny) return false;
    f.sources.clear();
    if (rate>0) {
        const double q=rate/(end-begin)/columns;
        for (int j=begin;j<end;++j) for (int i=0;i<columns;++i)
            f.sources.push_back({tick*.1,(tick+1)*.1,q,q,j*f.nx+column+i});
    }
    return true;
}

namespace
{
int resolution(int requested)
{
    return requested==2 || requested==4 || requested==8 ? requested : 0;
}
}

Channel::Channel(int res, Extent area, Bed bed, Timing clock, Inlet source)
    : timing(clock), inlet(source), top(area==Extent::Crossing?6:area==Extent::Local?North:North-4),
      field(((area==Extent::Extended?Valley::Width:East)-West)*resolution(res),
            (Valley::Height-2*top)*resolution(res),resolution(res)?1./res:1.)
{
    auto& f=field;
    if (!resolution(res)) return;
    f.roughness=.024;
    f.dry=1.e-6;
    f.openEast=true;
    f.section=(Ford-West)*res;
    // Aligned origins. Integer division maps all four children to one parent.
    const int stride=bed==Bed::Parent25 && res==8 ? 2 : 1;
    const double spacing=stride*f.dx;
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i)
        f.cells[j*f.nx+i].bed=RiverBed(West+(i/stride+.5)*spacing,top+(j/stride+.5)*spacing);
}

bool Channel::Tick(double inflow, const Observer& observe)
{
    auto& f=field;
    const int columns=inlet==Inlet::Width25 && f.dx==.125 ? 2 : 1;
    if (!SetInflow(f,0,top,tick,inflow,columns)) return false;
    const double end=(tick+1)*.1;
    // In the full map, the stationary 2.4 m reservoir contributes this
    // lower bound to both characteristic speeds, even with its gate shut.
    const double speed=std::sqrt(9.81*2.4);
    if (timing==Timing::Adaptive) {
        while (f.time<end) {
            if (!f.Step(end,speed) || (observe && !observe(*this))) return false;
        }
    } else {
        // Keep CFL and positivity checks active. Reject a shortened step in
        // this control so all grids reach exactly the same 25 endpoints.
        for (int k=1;k<=25;++k) {
            const double target=k==25 ? end : tick*.1+k*.004;
            if (!f.Step(target,speed) || f.time!=target || (observe && !observe(*this))) return false;
        }
    }
    ++tick;
    ford=0;
    for (int j=0;j<f.ny;++j) for (double offset:{-.8,.8}) {
        const int i=static_cast<int>((Ford+offset-West)/f.dx);
        ford=std::max(ford,f.cells[j*f.nx+i].water.h);
    }
    routes[0].Update(ford,.20,f.time);
    routes[1].Update(ford,.30,f.time);
    return true;
}

double Channel::BlockDepth() const
{
    const auto& f=field;
    if (f.dx!=.125) return ford;
    double h=0;
    for (double offset:{-.8,.8}) {
        const int i=2*static_cast<int>((Ford+offset-West)/.25);
        for (int j=0;j<f.ny;j+=2) {
            const int a=j*f.nx+i, b=a+f.nx;
            const double sum=f.cells[a].water.h+f.cells[a+1].water.h+
                             f.cells[b].water.h+f.cells[b+1].water.h;
            h=std::max(h,.25*sum);
        }
    }
    return h;
}

double Channel::BankDepth() const
{
    const auto& f=field;
    double h=0;
    for (int i=0;i<f.nx;++i)
        h=std::max({h,f.cells[i].water.h,f.cells[(f.ny-1)*f.nx+i].water.h});
    return h;
}
}
