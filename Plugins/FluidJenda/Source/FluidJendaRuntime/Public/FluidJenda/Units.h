#pragma once

// Convert at the application boundary. The solver only sees SI units.
namespace FluidJenda::Units
{
[[nodiscard]] constexpr double MetersToCentimeters(double m) noexcept { return m * 100.0; }
[[nodiscard]] constexpr double CentimetersToMeters(double cm) noexcept { return cm / 100.0; }
[[nodiscard]] constexpr double KmhToMetersPerSecond(double kmh) noexcept { return kmh / 3.6; }
[[nodiscard]] constexpr double LitersPerSecondToCubicMetersPerSecond(double lps) noexcept
{
    return lps / 1000.0;
}
}
