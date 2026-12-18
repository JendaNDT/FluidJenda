#pragma once
#include "FluidJenda/Flow.h"
#include "FluidJenda/Particles.h"
#include <array>

namespace FluidJenda {

// Open square vessel, vertical sides. SI units. Bottom is the elevation of
// the OUTSIDE of the base. The water and container share their vertical speed.
struct VesselGeometry {
    double width=.10, depth=.13, wall=.008, base=.008, dryMass=.18;
    double discharge=.62, drag=1.1;
    double Height() const { return depth+base; }
    double Capacity() const { return width*width*depth; }
    double Area() const { const double side=width+2*wall;return side*side; }
};

struct VesselReading {
    double time=0,bottom=0,velocity=0;
    double inside=0,inflow=0,displaced=0; // m³, m³/s, m³
    double mass=0,weight=0,buoyancy=0;     // kg, N, N
    double drag=0,grip=0,support=0;        // signed N, positive up
    double rimHead=0;                     // maximum head BEFORE withdrawal
    double impulseX=0,impulseY=0;          // horizontal impulse to guide this step
};

// One upright body centred on an internal vertex, covering a fraction
// of each of the four adjacent cells. No other bed edits on this footprint.
// Advance the grid first, then call exactly one of Hold/Release per interval.
// A rejected coupling leaves the supplied grid, body and reading unchanged.
class FLUIDJENDACORE_API Immersion {
public:
    // Start at rest above the surface. An initial load belongs to the caller.
    bool Attach(const Flow& grid,int x,int y,const VesselGeometry& geometry,
                double bottom,double initialWater=0);
    bool Hold(Flow& grid,double bottom);
    bool Release(Flow& grid);
    // Admit external water at rest before the next step. Returns accepted m³.
    // The source retains any excess. Preserves vertical momentum.
    // A bare volume is assumed to have the attached grid's material.
    double Admit(double volumeM3);
    double Admit(double volumeM3,FluidMaterial source) {
        return FluidInteraction{source,material}.CanTransfer()?Admit(volumeM3):0.;
    }
    // After lifting clear at rest, replace the contents by equal-volume
    // particles at grid world coordinates, origin (0,0). The spacing in
    // settings is a target. It is adjusted to preserve the entire volume.
    bool ToParticles(const Flow& grid,ParticleLiquid& target,ParticleSettings settings);
    const VesselReading& Read() const { return current; }
    const VesselGeometry& Geometry() const { return shape; }
private:
    struct Patch { std::size_t index=0; double base=0,bed=0; };
    struct Trial {
        VesselReading body;
        std::array<State,4> water{};
        std::array<double,4> beds{};
    };
    FluidMaterial material;
    VesselGeometry shape;
    VesselReading current;
    std::array<Patch,4> patches{};
    double dx=0;
    int nx=0,ny=0;
    bool Advance(Flow& grid,double bottom,bool free);
    bool Evaluate(const Flow& grid,double bottom,Trial& trial) const;
};
}
