#pragma once
#include "FluidJenda/Observations.h"
#include "FluidJenda/BodyTank.h"

namespace FluidJenda {
enum class SurfaceKind { Base, WithWaves };

// Borrowed for one call. Do not mutate the source during a batch.
// Exactly one owner: a grid (optionally with waves) or a displacement tank.
struct WaterView {
    const Flow* grid=nullptr;
    const SurfaceWaves* waves=nullptr;
    const BodyTank* tank=nullptr;
    std::uint32_t region=0,layer=0;
    std::uint64_t revision=0;
    Point3 origin{};
};
struct SurfaceReading {
    WaterStatus status=WaterStatus::Invalid;
    std::uint32_t region=0,layer=0;
    std::uint64_t revision=0;
    double time=0,age=0;
    bool hasColumn=false,hasSurface=false,hasWaves=false,hasCurrent=false;
    double bed=0,base=0,elevation=0,height=0,depth=0;
    Point3 normal{},current{}; // depth-averaged horizontal velocity only
    double verticalSpeed=0; // partial derivative of wave displacement at fixed XY
    std::int32_t materialId=0;
    double density=0,viscosity=0,bottomPressure=0;
};
[[nodiscard]] FLUIDJENDACORE_API SurfaceReading ProbeWater(
    const WaterView& view,const WaterQuery& query,SurfaceKind kind=SurfaceKind::Base);
[[nodiscard]] FLUIDJENDACORE_API std::vector<SurfaceReading> ProbeWaterBatch(
    const WaterView& view,const std::vector<WaterQuery>& queries,SurfaceKind kind=SurfaceKind::Base);
}
