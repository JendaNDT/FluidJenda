#pragma once

#if defined(UE_MODULE_NAME)
#include "HAL/Platform.h" // DLLIMPORT and DLLEXPORT for FLUIDJENDACORE_API without a PCH.
#endif
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace FluidJenda
{
// One layer of a stationary water body. Coordinates and heights are in metres.
// The lower left corner is included, the far edges are excluded.
struct KnownLevel
{
    std::size_t Columns, Rows;
    double OriginX, OriginY, CellSize;
    std::uint32_t Layer;
    double Level;
    double TimeSeconds;
    std::uint64_t Step;
    std::vector<double> Bed; // Bed[y * Columns + x], increasing y.
};

struct WaterQuery
{
    double X, Y;
    std::uint32_t Layer;
    double TimeSeconds;
    double MaxAgeSeconds;
};

enum class WaterStatus { Wet, Dry, Outside, Stale, Invalid };

struct WaterReading
{
    double Depth;
    std::optional<double> Surface; // No free surface over dry ground.
    double VelocityX, VelocityY;    // Metres per second.
};

struct WaterSample
{
    WaterStatus Status;
    double TimeSeconds;
    std::uint64_t Step;
    // Only Wet and Dry have a reading. Missing data must never imply a dry road.
    std::optional<WaterReading> Reading;
};

[[nodiscard]] FLUIDJENDACORE_API WaterSample SampleWater(
    const KnownLevel& grid, const WaterQuery& query) noexcept;
}
