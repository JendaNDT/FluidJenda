#pragma once
#include "WaveReplay.h"
#include <ostream>

namespace Wave
{
// Upstream cell averages just BEFORE the step. The outside column is
// sampled at x=39.875 m on the shared bed. Store conservative variables
// so partially dry cells never require dividing and reconstructing h*u.
inline bool recordOutside(const Flow& f,std::ostream& frames,std::ostream& states)
{
    const int column=(Shifted-West)*4-1;
    if (f.nx!=Width*4 || f.ny!=Rows || f.dx!=.25 ||
        f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny) return false;
    int count=0;
    for (int j=0;j<Rows;++j) {
        const auto& c=f.cells[j*f.nx+column];
        if (c.solid || c.east>c.bed ||
            c.bed!=Lab::RiverBed(Shifted-.125,(j+.5)*.25)) return false;
        const auto w=c.water;
        if (w.h==0 && w.qx==0 && w.qy==0) continue;
        states << f.steps+1 << ',' << j << ',' << w.h << ',' << w.qx << ',' << w.qy << '\n';
        ++count;
    }
    frames << f.steps+1 << ',' << f.time << ',' << count << '\n';
    return frames.good() && states.good();
}

inline bool readOutside(Flow& f,std::istream& frames,std::istream& states,int index)
{
    const int factor=f.ny/Rows;
    if ((factor!=1 && factor!=2) || f.ny!=factor*Rows || f.dx!=.25/factor) return false;
    int step,count;
    double start;
    if (!row(frames,step,start,count) || step!=index || start!=f.time ||
        count<0 || count>Rows) return false;
    std::array<FluidJenda::State,Rows> outside{};
    int previous=-1;
    for (int i=0;i<count;++i) {
        int j;
        FluidJenda::State w;
        if (!row(states,step,j,w.h,w.qx,w.qy) || step!=index || j<=previous || j>=Rows ||
            !(w.h>0) || !std::isfinite(w.h) || !std::isfinite(w.qx) || !std::isfinite(w.qy)) return false;
        outside[j]=w;
        previous=j;
    }
    f.westGhost.assign(f.ny,{});
    for (int j=0;j<f.ny;++j) {
        auto& c=f.westGhost[j];
        c.bed=Lab::RiverBed(Shifted-.125,(j/factor+.5)*.25);
        c.water=outside[j/factor];
    }
    return true;
}

// Actual signed transfer depends on BOTH sides of the interface. Keep the
// two volume directions separate and record rates before time integration.
inline void writeExchange(const Flow& f,int interval,std::ostream& out)
{
    Totals rates;
    double reverse=0;
    const auto& inlet=f.westGhost.empty()?f.westFlux:f.WestExchange();
    for (const auto& q:inlet) {
        rates.add(q,f.dx);
        if (q.active && q.volume<0) reverse-=q.volume*f.dx;
    }
    out << interval << ',' << f.time << ',' << f.lastDt << ',' << rates.water << ','
        << reverse << ',' << rates.x << ',' << rates.y << '\n';
}
}
