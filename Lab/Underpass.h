#pragma once
#include "FluidJenda/Drainage.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Lab
{
// The fixed 1 s clock lands exactly on both source events. Fast-forward
// processes every interval. Integrate time over threshold across crossings.
struct Underpass {
    static constexpr int Duration=300, Fields=15;
    static constexpr double Area=600, Threshold=12;
    FluidJenda::DrainageState water;
    double initial=0,maximum=0,above=0;
    int tick=0;
    const int scenario,drain;
    const bool reverse,valve,pump;
    Underpass(int mode,int capacity,bool highRiver=false,bool flap=false,bool motor=false)
        : scenario(mode),drain(capacity),reverse(highRiver),valve(flap),pump(motor)
    {
        initial=water.soil=mode==3?35.:0.;
    }
    bool Next()
    {
        if (tick>=Duration || scenario<0 || scenario>3 || drain<0 || drain>120) return false;
        FluidJenda::DrainageInput in;
        in.pipe=drain*.001;
        in.grate=.12;
        in.shaftCapacity=scenario>=2?1.5:0.;
        in.backwater=reverse && tick>=90 && tick<210;
        in.valve=valve;
        in.pump=pump?.03:0.;
        if (scenario<2) in.supply=scenario==0?.09:(tick<150?.18:0.);
        else {
            in.roof=1200;
            in.ground=4800;
            in.rain=tick<150?.108/3600.:0.;
            in.soilCapacity=36;
            in.infiltration=.054/3600.;
            in.evaporation=tick>=150?.0006/3600.:0.;
        }
        const double before=water.surface;
        if (!FluidJenda::Drain(water,in,1.) || std::abs(water.Residual(initial))>1.e-9) return false;
        const double after=water.surface;
        maximum=std::max(maximum,after);
        const double low=std::min(before,after),high=std::max(before,after);
        if (low>=Threshold && high>Threshold) above+=1.;
        else if (high>Threshold) above+=(high-Threshold)/(high-low);
        ++tick;
        return true;
    }
    std::array<double,Fields> Read() const
    {
        const auto& w=water;
        return {w.surface,w.surface/Area*100,maximum,above,w.rain+w.external,w.reverse,w.soil,
                w.shaft,w.outfall,w.pumped,w.evaporated,w.Residual(initial),initial,
                static_cast<double>(w.limit),w.Stored()};
    }
};
}
