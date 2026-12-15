#pragma once
#include "WaveReplay.h"
#include <ostream>

namespace Wave
{
// A prescribed outward rate may fall on a still-dry child of a wet
// 25 cm patch. Reserve water for the internal faces. Move only the
// unfillable volume demand to the nearest active face, trying the
// sibling first. Momentum rates and interval length remain unchanged.
inline bool routeReturns(Flow& f,Interval& target,std::ostream& log,double fraction=.25)
{
    if (f.ny!=2*Rows || f.westFlux.size()!=2*Rows || f.nx<1 ||
        f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny || f.dx!=.125 ||
        !(target.dt>0 && fraction>0 && fraction<=.5)) return false;
    const auto room=[&](int j) {
        const auto& q=f.westFlux[j];
        if (!q.active) return 0.;
        return q.volume+fraction*f.cells[j*f.nx].water.h*f.dx/target.dt;
    };
    double net=0;
    for (int j=0;j<f.ny;++j) {
        if (room(j)>=0) continue;
        double need=-room(j);
        for (int distance=1;distance<f.ny && need>0;++distance) {
            const int direction=j%2==0?1:-1;
            for (int k:{j+direction*distance,j-direction*distance}) {
                if (k<0 || k>=f.ny || room(k)<=0) continue;
                const double amount=std::min(need,room(k));
                f.westFlux[j].volume+=amount;
                f.westFlux[k].volume-=amount;
                need-=amount;
                log << target.index << ',' << j << ',' << k << ',' << amount*f.dx*target.dt << '\n';
                if (need==0) break;
            }
        }
        if (need>0) return false;
    }
    for (int j=0;j<Rows;++j) {
        auto& q=target.rates[j];
        const double changed=.5*(f.westFlux[2*j].volume+f.westFlux[2*j+1].volume);
        net+=changed-q.volume;
        q.volume=changed;
    }
    return log.good() && std::abs(net*.25*target.dt)<1e-12;
}
}
