#pragma once
#include "FluidJenda/FluidMaterial.h"

namespace FluidJenda {

// Liquid/ambient interface and optional homogeneous horizontal substrate.
// Zero surface tension preserves the original particle solver exactly.
struct Capillarity {
    double tensionNm=0; // N/m
    bool wetFloor=false;
    double contactAngleDeg=90; // equilibrium angle through the liquid
    bool Valid() const {
        return tensionNm>=0 && std::isfinite(tensionNm) &&
               contactAngleDeg>0 && contactAngleDeg<180;
    }
    // Explicit force accuracy bound. The particle displacement bound still applies.
    double StepLimit(double spacing,FluidMaterial material) const {
        if (!Valid() || !(spacing>0 && std::isfinite(spacing))) return 0;
        if (!tensionNm) return .1;
        const double t=.12*std::sqrt(material.DensityKgM3()*spacing*spacing*spacing/tensionNm);
        return t<.1?t:.1;
    }
};

// Reference only: gravity-free equilibrium on a plane, no hysteresis.
struct SphericalCap {
    double baseRadius=0,height=0,curvatureRadius=0,pressurePa=0;
    double Volume() const { return 3.141592653589793*height*(3*baseRadius*baseRadius+height*height)/6; }
};
FLUIDJENDACORE_API bool EquilibriumCap(double volumeM3,Capillarity surface,SphericalCap& out);
}
