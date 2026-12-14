#include "KnownLevelScenario.h"
#include "FluidJenda/Units.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace
{
using namespace FluidJenda;

constexpr WaterQuery Probe{-0.75, 2.25, 7, 12.0, 0.5};

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void Near(double actual, double expected, const char* quantity)
{
    if (!std::isfinite(actual) || std::abs(actual - expected) > 1e-10)
    {
        std::cerr << quantity << ": expected " << expected << ", got " << actual << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void CheckUnavailable(const WaterSample& sample, WaterStatus reason, const char* message)
{
    Require(sample.Status == reason && !sample.Reading, message);
}

void TestKnownLevel()
{
    const auto grid = Scenarios::MakeKnownLevel();
    const auto wet = SampleWater(grid, Probe);
    Require(wet.Status == WaterStatus::Wet && wet.Reading && wet.Reading->Surface,
            "a submerged bed must provide a surface");
    Require(wet.Step == 42 && wet.TimeSeconds == 12.0, "source step and time");
    Near(wet.Reading->Depth, 0.30, "wet depth in metres");
    Near(*wet.Reading->Surface, 311.0, "surface elevation");
    Near(wet.Reading->VelocityX, 0.0, "velocity x");
    Near(wet.Reading->VelocityY, 0.0, "velocity y");
    std::cout << "KnownLevel: depth = " << wet.Reading->Depth << " m\n";

    for (double x : {-0.25, 0.25})
    {
        auto query = Probe;
        query.X = x;
        const auto dry = SampleWater(grid, query);
        Require(dry.Status == WaterStatus::Dry && dry.Reading && !dry.Reading->Surface,
                "bed above or exactly at level must be dry");
        Near(dry.Reading->Depth, 0.0, "dry depth in metres");
    }
}

void TestBounds()
{
    const auto grid = Scenarios::MakeKnownLevel();
    auto at = [&grid](double x, double y) {
        return SampleWater(grid, {x, y, 7, 12.0, 0.5});
    };
    Require(at(-1.0, 2.0).Status == WaterStatus::Wet, "origin is included");
    Require(at(-0.5, 2.0).Status == WaterStatus::Dry, "interior edge selects next column");
    const auto upper = at(0.25, 2.5);
    Require(upper.Status == WaterStatus::Wet && upper.Reading, "second row");
    Near(upper.Reading->Depth, 0.05, "last cell in row-major order");
    CheckUnavailable(at(-1.001, 2.25), WaterStatus::Outside, "left of grid");
    CheckUnavailable(at(-0.75, 1.99), WaterStatus::Outside, "below grid");
    CheckUnavailable(at(0.5, 2.25), WaterStatus::Outside, "right edge is excluded");
    CheckUnavailable(at(-0.75, 3.0), WaterStatus::Outside, "top edge is excluded");
    auto query = Probe;
    query.Layer = 8;
    CheckUnavailable(SampleWater(grid, query), WaterStatus::Outside, "wrong layer");
}

void TestValidity()
{
    auto grid = Scenarios::MakeKnownLevel();
    auto query = Probe;
    query.TimeSeconds = 12.5;
    Require(SampleWater(grid, query).Status == WaterStatus::Wet, "age exactly at limit");
    query.TimeSeconds = 12.51;
    const auto stale = SampleWater(grid, query);
    CheckUnavailable(stale, WaterStatus::Stale, "expired reading");
    Require(stale.Step == 42 && stale.TimeSeconds == 12.0, "retain stale timestamp");
    query.TimeSeconds = 11.5;
    CheckUnavailable(SampleWater(grid, query), WaterStatus::Invalid, "future snapshot");
    query = Probe;
    query.MaxAgeSeconds = -0.5;
    CheckUnavailable(SampleWater(grid, query), WaterStatus::Invalid, "negative age limit");
    query = Probe;
    query.X = std::numeric_limits<double>::quiet_NaN();
    CheckUnavailable(SampleWater(grid, query), WaterStatus::Invalid, "nonfinite position");
    grid.CellSize = 0.0;
    CheckUnavailable(SampleWater(grid, Probe), WaterStatus::Invalid, "zero cell size");
    grid.CellSize = 0.5;
    grid.Bed[0] = std::numeric_limits<double>::infinity();
    CheckUnavailable(SampleWater(grid, Probe), WaterStatus::Invalid, "nonfinite bed");
    grid = Scenarios::MakeKnownLevel();
    grid.Bed.pop_back();
    CheckUnavailable(SampleWater(grid, Probe), WaterStatus::Invalid, "missing bed cell");
    grid.Columns = 0;
    CheckUnavailable(SampleWater(grid, Probe), WaterStatus::Invalid, "empty grid");
}

void TestUnits()
{
    using namespace FluidJenda::Units;
    Near(MetersToCentimeters(1.0), 100.0, "length in cm");
    Near(CentimetersToMeters(-75.0), -0.75, "coordinate in m");
    Near(KmhToMetersPerSecond(36.0), 10.0, "speed in m/s");
    Near(MetersToCentimeters(KmhToMetersPerSecond(36.0)), 1000.0, "speed in cm/s");
    Near(LitersPerSecondToCubicMetersPerSecond(250.0) * 40.0, 10.0, "volume in m^3");
    Near(2.0 * 2.0 * CentimetersToMeters(5.0), 0.20, "water on a 2 by 2 m patch");
}
}

int main(int argc, char** argv)
{
    if (argc != 2) return EXIT_FAILURE;
    const std::string_view suite(argv[1]);
    if (suite == "KnownLevel") TestKnownLevel();
    else if (suite == "Bounds") TestBounds();
    else if (suite == "Validity") TestValidity();
    else if (suite == "Units") TestUnits();
    else return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
