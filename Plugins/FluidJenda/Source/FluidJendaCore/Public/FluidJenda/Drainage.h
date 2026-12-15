#pragma once
#include "FluidJenda/Flow.h"

namespace FluidJenda
{
// SI. The roof and the pervious ground are disjoint horizontal footprints.
// Rates are m³/s, except rain, infiltration and evaporation in m/s.
struct DrainageInput {
    double roof=0, ground=0, coverage=1, rain=0, supply=0;
    double soilCapacity=0, infiltration=0, evaporation=0;
    double grate=0, shaftCapacity=0, pipe=0, pump=0;
    bool backwater=false, valve=false;
};
enum class DrainLimit { None, Grate, Network, River };
struct DrainageState {
    double surface=0, soil=0, shaft=0;
    double rain=0, external=0, reverse=0, evaporated=0, pumped=0, outfall=0;
    DrainLimit limit=DrainLimit::None;
    double Stored() const { return surface+soil+shaft; }
    double Residual(double initial) const {
        return Stored()+evaporated+pumped+outfall-initial-rain-external-reverse;
    }
};
// One constant forcing interval. The caller must split at every event.
FLUIDJENDACORE_API bool Drain(DrainageState& state,const DrainageInput& input,double dt);
}
