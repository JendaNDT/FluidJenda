#pragma once
#include "FluidJenda/FloatingVessel.h"

namespace FluidJenda {

// Instantaneous inventory, not integrated flux. All volumes in m³.
// Material above the opening is excluded from carried mass.
struct LoadReading {
    double inside=0, originalInside=0, originalAbove=0, originalAway=0;
    double fromOutside=0, massKg=0;
    Point3 waterCentre,combinedCentre; // world m, both dry centre if empty
};

// Advect provenance by stable particle index. Call Begin again after
// reseeding a solver, changing the vessel or reordering particles.
class FLUIDJENDACORE_API VesselLoad {
public:
    bool Begin(const FloatingVessel& body,const ParticleLiquid& water);
    bool Sample(const FloatingVessel& body,const ParticleLiquid& water);
    const LoadReading& Read() const { return reading; }
    double InitialVolume() const { return initial; }
    bool WasInside(std::size_t i) const { return i<original.size() && original[i]!=0; }

    // Build an initially level load in the vessel's LOCAL frame. Requires
    // an integer number of spacings across the cavity and vertical gravity.
    // Relax upright in isolation, then transfer positions to the starting
    // pose with the shell's velocity. The caller supplies the exterior water.
    static bool MakeFill(const FloatingVessel& body,ParticleSettings settings,
                         int layers,int steps,double dt,std::vector<LiquidParticle>& result);
private:
    std::vector<unsigned char> original;
    FluidMaterial material;
    LoadReading reading;
    double initial=0,spacing=0,time=0;
};
}
