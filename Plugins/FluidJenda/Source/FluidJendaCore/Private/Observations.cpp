#include "FluidJenda/Observations.h"
#include <cmath>

namespace FluidJenda
{
WaterSample SampleFlow(const Flow& f,const WaterQuery& query,std::uint32_t layer,
                       double originX,double originY) noexcept
{
    const auto missing=[&](WaterStatus status) {
        return WaterSample{status,f.time,f.steps,std::nullopt};
    };
    if (f.nx<1 || f.ny<1 || f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny ||
        !std::isfinite(f.dx) || f.dx<=0 || !std::isfinite(f.dry) || f.dry<0 ||
        !std::isfinite(f.time) || !std::isfinite(query.TimeSeconds) || query.TimeSeconds<f.time ||
        !std::isfinite(query.MaxAgeSeconds) || query.MaxAgeSeconds<0 ||
        !std::isfinite(query.X) || !std::isfinite(query.Y) ||
        !std::isfinite(originX) || !std::isfinite(originY)) return missing(WaterStatus::Invalid);
    const double x=(query.X-originX)/f.dx,y=(query.Y-originY)/f.dx;
    if (query.Layer!=layer || x<0 || y<0 || x>=f.nx || y>=f.ny) return missing(WaterStatus::Outside);
    if (query.TimeSeconds-f.time>query.MaxAgeSeconds) return missing(WaterStatus::Stale);
    const auto& cell=f.cells[static_cast<std::size_t>(y)*f.nx+static_cast<std::size_t>(x)];
    if (cell.solid) return missing(WaterStatus::Outside);
    const auto& w=cell.water;
    const double u=w.h>f.dry?w.qx/w.h:0,v=w.h>f.dry?w.qy/w.h:0;
    if (w.h<0 || !std::isfinite(w.h+cell.bed) || !std::isfinite(w.qx) || !std::isfinite(w.qy) ||
        !std::isfinite(u) || !std::isfinite(v)) return missing(WaterStatus::Invalid);
    if (!w.h) return {WaterStatus::Dry,f.time,f.steps,WaterReading{0,std::nullopt,0,0}};
    return {WaterStatus::Wet,f.time,f.steps,WaterReading{w.h,cell.bed+w.h,u,v}};
}

std::optional<WaterBudget> ReadWaterBudget(const Flow& f,double initial) noexcept
{
    if (f.nx<1 || f.ny<1 || f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny ||
        !(f.dx>0) || initial<0 || f.added<0 || f.lost<0) return std::nullopt;
    double sum=0;
    for (const auto& cell:f.cells) {
        if (cell.water.h<0 || (cell.solid && cell.water.h!=0)) return std::nullopt;
        sum+=cell.water.h;
    }
    const double stored=sum*f.dx*f.dx;
    const double residual=stored+f.lost-initial-f.added;
    if (!std::isfinite(residual)) return std::nullopt;
    return WaterBudget{initial,f.added,f.lost,stored,residual};
}
}
