#pragma once
#include "FluidJenda/Particles.h"
#include <cstdint>

namespace FluidJenda {

enum class PairKind : std::uint32_t { None, Oil, Solution };
enum class MixStatus { Ok, UnsupportedPair, Invalid, ThinLayer, Moving, Unresolved };
enum class MixStart { Layered, Inverted, Stirred, Drop, Dissolving, Uniform, Cosine };
enum class Medium { Outside, Water, Oil, Solution, Interface };

struct PairProfile {
    PairKind kind=PairKind::None;
    double temperatureC=20, tension=0, angleDeg=90;
    double permeability=3.2e-6; // m², effective resistance of the two phases
    double diffusivity=0, releaseRate=0; // m²/s and 1/s
    static constexpr std::uint32_t Table=1;
    static constexpr const char* Source="FluidJenda v53 homogeneous presets + v62 model table 1";
};
FLUIDJENDACORE_API MixStatus SelectPair(FluidInteraction pair,PairProfile& out);

struct FLUIDJENDACORE_API OpticalSample {
    double index=1;
    Point3 absorption{},scattering{}; // RGB, inverse metres
    Point3 Transmission(double pathM) const;
};
struct MixProperties {
    double density=0,viscosity=0;
    OpticalSample optical;
};
// Fixed at 20 C. The table covers solute mass fraction 0..1.
FLUIDJENDACORE_API bool SolutionAt(double fraction,double temperatureC,MixProperties& out);
FLUIDJENDACORE_API bool HoneyCharge(double addedWaterKg,double honeyKg,double initialWaterFraction,
                                   double& totalWaterKg,double& dryKg);

struct MixCell {
    double water=0,other=0,reserve=0; // kg, other is oil or dissolved model solute
};
struct MixSample {
    Medium medium=Medium::Outside;
    std::uint32_t layer=0; // water 1, oil 2, solution 3, unresolved interface 0
    double otherMassFraction=0,oilVolumeFraction=0,pressurePa=0;
    MixProperties fluid;
    MixCell masses;
};
struct MixTotals {
    MixCell kg;
    double volume=0,variance=0,mean=0,overlap=0,oilBelow=0;
};
struct InterfaceStats {
    std::size_t drops=0;
    double largestDropDiameter=0;
};
struct Displacement {
    double waterM3=0,oilM3=0,forceN=0;
};
struct MixDrive {
    Point3 tankAcceleration{}; // SI, relative to a nonrotating frame
    double stir=0; // signed prescribed speed in the solution reference grid
};
struct LayerColumn {
    MixCell mass;
    Point3 momentum{}; // only representable at rest in this reduced model
};
struct LayerGrid {
    PairProfile profile;
    int side=0;
    std::uint32_t map=0;
    std::uint64_t tick=0;
    double time=0;
    std::vector<LayerColumn> columns; // one column per XY, water below oil
};

class FLUIDJENDACORE_API Mixture {
    friend struct ThermalDrying;
public:
    using Bytes=std::vector<std::uint8_t>;
    // 10 cm square footprint. Oil profile uses a rigid 7 cm lid. Solutions
    // use moving vertical mass layers. All lengths in the public API are SI.
    MixStatus Start(PairProfile profile,int side,MixStart initial,double waterKg,double otherKg,
                    std::uint32_t mapId=6201);
    bool Step(double dt,MixDrive drive={});
    MixSample Sample(Point3 position) const;
    MixTotals Totals() const;
    InterfaceStats Droplets() const;
    Displacement Buoyancy(Point3 lo,Point3 hi) const;
    MixStatus Collapse(LayerGrid& out) const;
    bool Expand(const LayerGrid& grid);
    Bytes Save() const;
    bool Restore(const Bytes& data,std::uint32_t expectedMap);
    int Side() const { return n; }
    int Depth() const { return nz; }
    double Pitch() const { return n?.1/n:0; }
    double Time() const { return time; }
    std::uint64_t Tick() const { return tick; }
    double PeakFluxSpeed() const { return speed; }
    double MaxPressureResidual() const { return residual; }
    const PairProfile& Profile() const { return cfg; }
    const std::vector<MixCell>& Cells() const { return cells; }
    bool ThinLayer() const;
private:
    PairProfile cfg;
    int n=0,nz=0;
    std::uint32_t map=0;
    std::uint64_t tick=0;
    double time=0,speed=0,residual=0,initialWater=0,initialOther=0;
    std::vector<MixCell> cells;
    bool Valid() const;
    bool OilStep(double dt,Point3 acceleration);
    bool SolutionStep(double dt,double stir);
};
}
