#include "FluidJenda/Whitewater.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
void Whitewater::Observe(const Region& r)
{
    if (!r.grid || !r.foam) {*this={};return;}
    if (r.id!=regionId || r.map!=map || r.tick<tick) *this={};
    if (tick==r.tick) return;
    tick=r.tick;regionId=r.id;map=r.map;
    trail.erase(std::remove_if(trail.begin(),trail.end(),[&](const auto& e){
        return r.grid->time-e.time>.25;
    }),trail.end());
    for (const auto& e:r.lastEvents)
        if (e.tick==tick && e.pressure>0 && trail.size()<4096) trail.push_back(e);
}
WhitewaterFrame Whitewater::Read(const Region& r,std::size_t budget) const
{
    WhitewaterFrame f;
    if (!r.grid || !r.foam || !budget) return f;
    f.cells=r.foam->Appearance(*r.grid);
    if (f.cells.empty()) return f;
    const auto& air=r.foam->Bubbles();
    const auto count=std::min(budget,air.size());
    const auto level=[&](Point3 p){
        const auto& c=r.grid->cells[std::size_t(p.y/r.grid->dx)*r.grid->nx+std::size_t(p.x/r.grid->dx)];
        return c.bed+c.water.h;
    };
    for (std::size_t i=0;i<count;++i) {
        const auto& b=air[i*air.size()/count];
        auto p=b.position;
        p.z=level(p)-p.z;f.air.push_back({p,b.radius});
    }
    if (r.id!=regionId || r.map!=map || r.tick!=tick) return f;
    for (auto it=trail.rbegin();it!=trail.rend() && count+f.spray.size()<budget;++it) {
        const double t=r.grid->time-it->time;
        if (t<0 || t>.25) continue;
        const double speed=std::min(1.1,.65*it->pressure/it->mass);
        const int jets=it->mass>=.0005?6:1;
        for (int j=0;j<jets && count+f.spray.size()<budget;++j) {
            const double angle=2.39996323*(double(it->id%4096)+j*13);
            const double u=speed*(.64+.35*std::sin(3*angle));
            const double z=t*(u-4.905*t);
            if (z<0) continue;
            Point3 p=it->position;
            if (!(p.x>=0 && p.x/r.grid->dx<r.grid->nx && p.y>=0 && p.y/r.grid->dx<r.grid->ny)) continue;
            p.z=level(p)+z;
            p.x+=.6*speed*t*std::cos(angle);p.y+=.6*speed*t*std::sin(angle);
            f.spray.push_back({p,.00065+.00025*std::cos(angle)});
        }
    }
    return f;
}
}
