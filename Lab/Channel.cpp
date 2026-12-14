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

bool SetInflow(FluidJenda::Flow& f, int column, int top, int tick, double rate)
{
    if (!std::isfinite(rate) || rate<0 || tick<0 || tick>=100000000 ||
        column<0 || column>=f.nx || top<0 || top>29 ||
        (f.dx!=1. && f.dx!=.5 && f.dx!=.25 && f.dx!=.125)) return false;
    const int res=static_cast<int>(1./f.dx);
    const int begin=(29-top)*res, end=(35-top)*res;
    if (end>f.ny) return false;
    f.sources.clear();
    if (rate>0) {
        const double q=rate/(end-begin);
        for (int j=begin;j<end;++j)
            f.sources.push_back({tick*.1,(tick+1)*.1,q,q,j*f.nx+column});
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

Channel::Channel(int res, Extent area)
    : top(area==Extent::Local?North:North-4),
      field(((area==Extent::Local?East:Valley::Width)-West)*resolution(res),
            ((area==Extent::Local?South:South+4)-top)*resolution(res),resolution(res)?1./res:1.)
{
    auto& f=field;
    if (!resolution(res)) return;
    f.roughness=.024;
    f.dry=1.e-6;
    f.openEast=true;
    f.section=(Ford-West)*res;
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i)
        f.cells[j*f.nx+i].bed=RiverBed(West+(i+.5)*f.dx,top+(j+.5)*f.dx);
}

bool Channel::Tick(double inflow)
{
    auto& f=field;
    if (!SetInflow(f,0,top,tick,inflow)) return false;
    const double end=(tick+1)*.1;
    // In the full map, the stationary 2.4 m reservoir contributes this
    // lower bound to both characteristic speeds, even with its gate shut.
    while (f.time<end) if (!f.Step(end,std::sqrt(9.81*2.4))) return false;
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

double Channel::BankDepth() const
{
    const auto& f=field;
    double h=0;
    for (int i=0;i<f.nx;++i)
        h=std::max({h,f.cells[i].water.h,f.cells[(f.ny-1)*f.nx+i].water.h});
    return h;
}
}
