#include "FluidJenda/KnownLevel.h"

#include <cmath>

namespace FluidJenda
{
WaterSample SampleWater(const KnownLevel& grid, const WaterQuery& query) noexcept
{
    const auto unavailable = [&grid](WaterStatus status) {
        return WaterSample{status, grid.TimeSeconds, grid.Step, std::nullopt};
    };

    // Validate shape without multiplying potentially overflowing dimensions.
    if (grid.Columns == 0 || grid.Rows == 0 ||
        grid.Bed.size() / grid.Columns != grid.Rows || grid.Bed.size() % grid.Columns != 0 ||
        !std::isfinite(grid.OriginX) || !std::isfinite(grid.OriginY) ||
        !std::isfinite(grid.CellSize) || grid.CellSize <= 0 ||
        !std::isfinite(grid.Level) || !std::isfinite(grid.TimeSeconds) ||
        !std::isfinite(query.X) || !std::isfinite(query.Y) ||
        !std::isfinite(query.TimeSeconds) || query.TimeSeconds < grid.TimeSeconds ||
        !std::isfinite(query.MaxAgeSeconds) || query.MaxAgeSeconds < 0)
    {
        return unavailable(WaterStatus::Invalid);
    }

    const double x = (query.X - grid.OriginX) / grid.CellSize;
    const double y = (query.Y - grid.OriginY) / grid.CellSize;
    if (query.Layer != grid.Layer || x < 0 || y < 0 ||
        x >= static_cast<double>(grid.Columns) || y >= static_cast<double>(grid.Rows))
    {
        return unavailable(WaterStatus::Outside);
    }
    if (query.TimeSeconds - grid.TimeSeconds > query.MaxAgeSeconds)
    {
        return unavailable(WaterStatus::Stale);
    }

    const auto index = static_cast<std::size_t>(y) * grid.Columns + static_cast<std::size_t>(x);
    const double depth = grid.Level - grid.Bed[index];
    if (!std::isfinite(depth))
    {
        return unavailable(WaterStatus::Invalid);
    }
    if (depth <= 0.0)
    {
        return {WaterStatus::Dry, grid.TimeSeconds, grid.Step,
                WaterReading{0.0, std::nullopt, 0.0, 0.0}};
    }
    return {WaterStatus::Wet, grid.TimeSeconds, grid.Step,
            WaterReading{depth, grid.Level, 0.0, 0.0}};
}
}
