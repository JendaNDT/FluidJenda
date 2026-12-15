#pragma once
#include "FluidJenda/Flow.h"
#include "FluidJenda/KnownLevel.h"

namespace FluidJenda
{
// Single owning cell. Never smooth across a wall or mix bridge and channel layers.
[[nodiscard]] FLUIDJENDACORE_API WaterSample SampleFlow(
    const Flow& field, const WaterQuery& query, std::uint32_t layer=0,
    double originX=0, double originY=0) noexcept;

struct WaterBudget {
    double initial, added, lost, stored, residual;
};
[[nodiscard]] FLUIDJENDACORE_API std::optional<WaterBudget> ReadWaterBudget(
    const Flow& field, double initial) noexcept;
}
