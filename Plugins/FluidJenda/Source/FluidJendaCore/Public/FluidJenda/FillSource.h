#pragma once
#include "FluidJenda/FloatingVessel.h"

namespace FluidJenda {

// Horizontal, isolated cavity. Signed remaining mass to the lowest
// (level) rim in kg. Valid for free flotation without support.
inline double FlotationReserve(VesselGeometry g,double insideM3,FluidMaterial material={})
{
    return material.MassKg(g.Area()*g.Height()-insideM3)-g.dryMass;
}

// Finite external supply. Credit accrues only up to the metered volume.
// Temporarily blocked emissions remain available for the next call.
class FLUIDJENDACORE_API FillSource {
public:
    bool Start(double volumeM3,double rateM3s,FluidMaterial fluid={});
    bool Advance(ParticleLiquid& water,const FloatingVessel& body,double dt);
    double Delivered() const { return delivered; }
    double Remaining() const { return capacity-delivered; }
    double Pending() const { return metered-delivered; }
private:
    FluidMaterial material;
    double capacity=0,rate=0,metered=0,delivered=0;
    std::size_t next=0;
};
}
