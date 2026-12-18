#pragma once
#include "FluidJenda/Flow.h"
#include "FluidJenda/Particles.h"
#include <cstdint>

namespace FluidJenda {

// Visual tracers only. Neither the area of foam nor the entrained air is
// part of liquid mass, momentum, pressure or buoyancy.
struct FoamSettings {
    double halfLife=1.6;             // seconds, supplied per material
    double start=.12,stop=.05;       // dimensionless activity thresholds
    double areaPerJ=.065;           // m²/J
    double rise=.10;                // m/s relative to the column
    double maxDepth=.14;            // m
};
struct FoamInput {
    std::uint64_t source=0;
    Point3 position{};
    double energy=0,relativeSpeed=0,shear=0,overflow=0; // J, m/s, 1/s, m³/s
};
struct AirSample {
    Point3 position{}; // XY in Flow coordinates, Z = depth below local surface
    double radius=0,rise=0,air=0; // radius of representative bubble, speed, packet m³
};
struct FoamPatch {
    double area=0;                 // m², limited to cell area
    bool active=false;
    std::uint64_t source=0;
    double since=0,duration=0;
    Point3 position{};
};
struct FoamBalance {
    double generated=0,returned=0,decayed=0,dried=0,saturated=0; // m²
    double vented=0,discarded=0; // air m³
};
struct FoamLook {
    double coverage=0,airFraction=0,brightening=0,haze=0;
};

class FLUIDJENDACORE_API Aeration {
public:
    bool Reset(const Flow& grid,FoamSettings settings={});
    // grid contains the accepted velocity and depth at the END of this step.
    bool Advance(const Flow& grid,double dt,const std::vector<FoamInput>& sources={});
    bool Remap(const Flow& next);
    bool AddAir(const Flow& grid,AirSample sample);
    bool Seed(const Flow& grid,std::size_t cell,double area);
    bool Compatible(const Flow& grid) const;
    double Area() const;
    const auto& Patches() const { return patches; }
    const auto& Bubbles() const { return bubbles; }
    const auto& Balance() const { return balance; }
    double Time() const { return time; }
    std::vector<FoamLook> Appearance(const Flow& grid) const;
private:
    friend class RegionCodec;
    FoamSettings cfg;
    int nx=0,ny=0,material=0;
    double dx=0,time=0;
    std::vector<FoamPatch> patches;
    std::vector<AirSample> bubbles;
    FoamBalance balance;
    bool Update(const Flow& grid,double dt,const std::vector<FoamInput>& sources);
    void Deposit(std::size_t i,double area);
};

struct StreamConnectivity {
    std::size_t components=0,largest=0,isolated=0;
};
// Connectivity of water centres in units of their actual sample spacing.
FLUIDJENDACORE_API StreamConnectivity MeasureStream(const ParticleLiquid& liquid,double supports=1.55);
}
