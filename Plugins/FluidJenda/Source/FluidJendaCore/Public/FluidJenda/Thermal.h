#pragma once
#include "FluidJenda/FluidMaterial.h"
#include <cstdint>
#include <vector>

namespace FluidJenda {
class Region;
class Mixture;

enum class HeatStatus { Ok, Unsupported, Invalid };
enum class HeatEventKind : std::uint8_t { Freeze, Melt, Evaporate, Boil, Condense, Drip, Exhaust };
struct HeatEvent {
    HeatEventKind kind{};
    std::uint64_t id=0,tick=0;
    double seconds=0,kg=0,joules=0,impulseNs=0;
};
struct WaterProperties {
    double density=0,viscosity=0,conductivity=0; // kg/m³, Pa s, W/(m K)
};
struct WaterHeat {
    // SI. Zero enthalpy is liquid water at melting point.
    static constexpr double MeltK=273.15, BoilK=373.15, ReferenceK=293.15, PressurePa=101325;
    static constexpr double LiquidCp=4180, IceCp=2100, GasCp=1860, Fusion=333550, Vaporization=2257000;
    static constexpr double IceDensity=917, IceConductivity=2.2, GasConductivity=.025;
    static constexpr double AtBoil=100*LiquidCp;
    static constexpr double SteamH(double k) { return AtBoil+Vaporization+GasCp*(k-BoilK); }
    static FLUIDJENDACORE_API bool Liquid(double kelvin,WaterProperties& out);
    static FLUIDJENDACORE_API double SaturationKgM3(double kelvin);
};

struct HeatSetup {
    double waterKg=.3,waterK=293.15,iceFraction=0;
    double bodyK=293.15,bodyCapacity=418,conductance=0; // J/K, W/K
    double lidK=283.15,headM3=.004,pressurePa=101325;
    std::uint32_t map=6301;
};
struct HeatInput {
    double heaterW=0,ambientW=0,dissipationW=0;
    double evaporationM3s=0,mixingM3s=0,condensationM3s=0,ventM3s=0;
    double mistFraction=0; // share of condensation nucleated in the cooled gas at the lid
};
struct HeatLedger {
    double heaterJ=0,ambientJ=0,dissipationJ=0,bodyToPoolJ=0,lidJ=0;
    double evaporatedKg=0,boiledKg=0,condensedKg=0,returnedKg=0;
    double exhaustKg=0,exhaustJ=0,transportKg=0,transportJ=0,throughputJ=0;
};
struct ThermalSurface {
    double iceDepthM=0,displacedM3=0,levelM=0,freeAreaM2=0,flowFactor=0,waterEquivalentM=0;
    double OpenFlux(double unobstructedM3s) const { return flowFactor*unobstructedM3s; }
    double SurfaceZ(double waveM) const { return levelM+waveM*flowFactor; }
};
struct HeatSample {
    double time=0,waterK=0,bodyK=0,iceKg=0,liquidKg=0,vaporKg=0,filmKg=0;
    double mistKg=0,mistExtinctionPerM=0;
    double humidity=0,gasNearKg=0,gasFarKg=0,energyJ=0,errorJ=0,errorKg=0;
    double iceFraction=0,liquidFraction=0,vaporFraction=0;
    WaterProperties liquid;
    ThermalSurface surface;
    HeatLedger ledger;
};
// One well-mixed 10 x 10 cm pool, a finite thermal mass and two gas zones.
// The lid is thermostated. No ice load-bearing or variable pressure model.
class FLUIDJENDACORE_API ThermalChamber {
public:
    using Bytes=std::vector<std::uint8_t>;
    static constexpr unsigned StateBytes=312;
    HeatStatus Reset(const HeatSetup& setup,FluidMaterial material={});
    HeatStatus ImportPool(const Region& previous);
    HeatStatus ImportMixture(const Mixture& previous);
    bool Step(double seconds,const HeatInput& input={});
    bool Advance(unsigned count,double fixedStep,const HeatInput& input={});
    bool TransferTo(ThermalChamber& destination,double liquidKg);
    double MaxStep(const HeatInput& input) const;
    HeatSample Sample() const;
    const std::vector<HeatEvent>& Events() const { return events; }
    std::uint64_t Tick() const { return tick; }
    Bytes Save() const;
    bool Restore(const Bytes& data,std::uint32_t expectedMap);
    // Render LOD changes sampling cadence only.
    bool PresentDue(bool distant) const { return !distant || tick%4==0; }
private:
    struct Portion { double kg=0,h=0; };
    HeatSetup cfg;
    Portion pool,nearGas,farGas;
    double bodyJ=0,film=0,mist=0,time=0;
    std::uint64_t tick=0,nextId=1;
    HeatLedger book;
    std::vector<HeatEvent> events;
    bool Valid() const;
    bool Integrate(double dt,const HeatInput& input);
    void Emit(HeatEventKind kind,double kg,double heat,double impulse=0);
    static Portion Take(Portion& from,double kg);
    template<class Self,class Visitor> static void Fields(Self& chamber,Visitor visit);
};

// Isothermal, externally metered drying. Carrier water only, 20 C reservoir.
// No phase curve for the solute or oil is assumed.
struct DryingReceipt { double waterKg=0,soluteKg=0,vaporJ=0,externalJ=0; };
FLUIDJENDACORE_API HeatStatus DrySolution(Mixture& solution,double waterKg,DryingReceipt& out);
}
