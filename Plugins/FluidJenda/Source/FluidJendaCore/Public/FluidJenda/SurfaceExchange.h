#pragma once
#include "FluidJenda/Flow.h"
#include "FluidJenda/Particles.h"

#include "FluidJenda/SurfaceWaves.h"

namespace FluidJenda {

// Positive volume carried by the batch. Momentum in kg m/s in the direction
// of the moving water. The shallow-water state only accepts x and y. On
// landing the signed z component is the impulse delivered to the support.
struct ExchangeReceipt {
    double volume=0;
    Point3 momentum{};
    double massKg=0;
};

enum class PoolStatus { Coupled, Disabled, Geometry, Boundary, Dry, Bed, Depth, Amplitude, Invalid };

struct PoolReading {
    PoolStatus status=PoolStatus::Invalid;
    double base=0;  // absolute z
    WaveSample wave{};
    double Height() const { return base+wave.elevation; }
};
struct WaterImpact {
    std::size_t particle=0,cell=0; // indices immediately before this transaction
    Point3 position{},normal{};
    double massKg=0, approach=0, radius=0, pressureNs=0;
};
struct ImpactReport {
    PoolStatus status=PoolStatus::Invalid;
    ExchangeReceipt receipt{};
    std::vector<WaterImpact> events;
    Point3 supportMoment{}; // angular impulse delivered about particle-space origin
    double time=0, rise=0, incomingJ=0, gridDeltaJ=0, budgetJ=0, waveDeltaJ=0, gain=0;
};

// Co-oriented SI spaces. The lower-left corner of cell (0,0), at grid datum
// zero, is at origin in particle coordinates. Operations are instantaneous
// between synchronized steps. A rejected batch changes neither state nor
// receipt. These internal moves do not count as external Flow sources/sinks.
class FLUIDJENDACORE_API SurfaceExchange {
public:
    explicit SurfaceExchange(Point3 gridOrigin={}):origin(gridOrigin) {}
    // Replace submerged sample sites with equal-mass particles, inheriting
    // the local depth-averaged velocity. The caller defines the scoop shape.
    bool Take(Flow& grid,ParticleLiquid& liquid,const std::vector<Point3>& sites,
              ExchangeReceipt& receipt) const;
    // The caller excludes water still held by a container. A particle must
    // touch the local surface. Surviving particles retain their relative order.
    bool Land(Flow& grid,ParticleLiquid& liquid,const std::vector<std::size_t>& indices,
              ExchangeReceipt& receipt) const;
    // A closed rectangular still pool. Pass only released particle indices.
    // On unsupported geometry Land handles the batch and disables the wave field.
    // Neither failed validation nor an empty batch publishes a new report.
    bool LandWaves(Flow& grid,ParticleLiquid& liquid,const std::vector<std::size_t>& indices,
                   SurfaceWaves& waves,ImpactReport& report,double efficiency=.25) const;
    static PoolStatus Classify(const Flow& grid,const SurfaceWaves& waves);
    bool ReadPool(const Flow& grid,const SurfaceWaves& waves,Point3 p,PoolReading& out) const;
    // Locate the open column under a point. Height is in particle coordinates.
    bool Column(const Flow& grid,Point3 p,std::size_t& index,double& surface) const;
private:
    Point3 origin;
};
}
