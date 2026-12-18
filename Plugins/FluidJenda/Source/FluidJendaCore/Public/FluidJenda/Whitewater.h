#pragma once
#include "FluidJenda/Region.h"

namespace FluidJenda {
struct OpticalPoint {
    Point3 position; // local metres
    double radius=0;
};
struct WhitewaterFrame {
    std::vector<FoamLook> cells;
    std::vector<OpticalPoint> air,spray;
};
// One presentation instance per region. Observe each accepted substep.
// Dropping or rebuilding trails has no effect on simulation state.
class FLUIDJENDACORE_API Whitewater {
public:
    void Observe(const Region& region);
    WhitewaterFrame Read(const Region& region,std::size_t budget) const;
private:
    std::uint64_t tick=0;
    std::uint32_t regionId=0,map=0;
    std::vector<ImpactEvent> trail;
};
}
