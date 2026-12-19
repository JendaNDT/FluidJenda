#pragma once
#if defined(UE_MODULE_NAME)
#include "HAL/Platform.h" // DLLIMPORT and DLLEXPORT for FLUIDJENDACORE_API without a PCH.
#endif
#include <cmath>
#include <cstdint>

namespace FluidJenda {

// One homogeneous, incompressible phase per domain. The default preserves
// the original water calibration. Dynamic viscosity is in Pa s.
class FluidMaterial {
public:
    constexpr FluidMaterial() = default;
    static constexpr FluidMaterial Water() { return {}; }
    static constexpr FluidMaterial Oil() { return {2,900.,.065}; }
    static constexpr FluidMaterial Honey() { return {3,1420.,10.}; }

    // IDs 1..3 are reserved. Keep the output unchanged on invalid input.
    static bool TryCustom(std::int32_t id,double densityKgM3,double viscosityPaS,
                          FluidMaterial& out) {
        if (id<4 || !(densityKgM3>0 && std::isfinite(densityKgM3)) ||
            !(viscosityPaS>=0 && std::isfinite(viscosityPaS)) ||
            !std::isfinite(viscosityPaS/densityKgM3)) return false;
        out=FluidMaterial(id,densityKgM3,viscosityPaS);
        return true;
    }

    constexpr std::int32_t Id() const { return key; }
    constexpr double DensityKgM3() const { return rho; }
    constexpr double DynamicViscosityPaS() const { return mu; }
    constexpr double KinematicViscosityM2s() const { return mu/rho; }
    constexpr double MassKg(double volumeM3) const { return rho*volumeM3; }
    constexpr double SpecificWeightNPerM3(double gravity=9.81) const { return rho*gravity; }
    // Gauge pressure under a static column, with non-negative depth in m.
    constexpr double HydrostaticPressurePa(double depthM,double gravity=9.81) const {
        return SpecificWeightNPerM3(gravity)*depthM;
    }
    constexpr bool operator==(FluidMaterial b) const {
        return key==b.key && rho==b.rho && mu==b.mu;
    }
    constexpr bool operator!=(FluidMaterial b) const { return !(*this==b); }

private:
    constexpr FluidMaterial(std::int32_t id,double density,double viscosity)
        : key(id),rho(density),mu(viscosity) {}
    std::int32_t key=1;
    double rho=1000.,mu=.001;
};

// Physical classification is separate from the solver's capabilities.
// In particular, dissolution needs a transported concentration field.
enum class FluidRelation { Identical, Immiscible, Soluble, Unspecified };
struct FluidInteraction {
    FluidMaterial first,second;
    constexpr bool CanTransfer() const { return first==second; }
    constexpr FluidRelation Relation() const {
        if (CanTransfer()) return FluidRelation::Identical;
        if (Pair(FluidMaterial::Water(),FluidMaterial::Oil())) return FluidRelation::Immiscible;
        if (Pair(FluidMaterial::Water(),FluidMaterial::Honey())) return FluidRelation::Soluble;
        return FluidRelation::Unspecified;
    }
private:
    constexpr bool Pair(FluidMaterial a,FluidMaterial b) const {
        return (a==first && b==second) || (a==second && b==first);
    }
};
}
