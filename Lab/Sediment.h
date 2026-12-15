#pragma once
#include "FluidJenda/Flow.h"
#include <algorithm>
#include <cmath>

namespace Lab
{
// Optional single control volume with a prescribed throughflow. Equal clean
// inflow replaces the water carrying sediment away. No feedback on the valley.
struct Sediment {
    double bedKg=0,suspendedKg=0,exportedKg=0;
    double Total() const { return bedKg+suspendedKg+exportedKg; }

    bool Step(FluidJenda::Flow& column,double rock,double scourKgPerSecond,
              double settlingPerSecond,double flowM3PerSecond,double dt)
    {
        constexpr double density=1600.; // bulk dry kg/m³, illustrative
        if (column.cells.size()!=1 || column.nx!=1 || column.ny!=1 || column.cells[0].solid ||
            !std::isfinite(rock) || !(dt>0)) return false;
        for (double v:{bedKg,suspendedKg,exportedKg,scourKgPerSecond,settlingPerSecond,flowM3PerSecond,dt})
            if (v<0 || !std::isfinite(v)) return false;
        const auto& c=column.cells[0];
        const double kgPerMetre=density*column.dx*column.dx;
        if (!(std::abs((c.bed-rock)*kgPerMetre-bedKg)<1.e-8)) return false;
        auto next=*this;
        if (c.water.h<=column.dry) {
            next.bedKg+=suspendedKg;
            next.suspendedKg=0;
        } else {
            const double detached=std::min(bedKg,scourKgPerSecond*dt);
            next.bedKg-=detached;
            next.suspendedKg+=detached;
            const double carried=next.suspendedKg*std::min(1.,flowM3PerSecond*dt/column.Volume());
            next.suspendedKg-=carried;
            next.exportedKg+=carried;
            const double deposited=next.suspendedKg*(-std::expm1(-settlingPerSecond*dt));
            next.suspendedKg-=deposited;
            next.bedKg+=deposited;
        }
        if (!(std::abs(next.Total()-Total())<1.e-9) ||
            !column.EditTerrain({{0,rock+next.bedKg/kgPerMetre}},0)) return false;
        *this=next;
        return true;
    }
};
}
