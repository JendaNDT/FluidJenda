#pragma once
#include "FluidJenda/Immersion.h"

namespace FluidJenda {

// Origin at the centre of the opening. A positive angle lowers the +X rim.
// Prescribe a pose per substep. Keep changes in wall position small compared
// with the particle radius. Like Step(), contact is discrete, not swept.
class FLUIDJENDACORE_API OpenVessel final : public ParticleBoundary {
public:
    bool Set(VesselGeometry vessel, Point3 rimCentre, double radians);
    Point3 Local(Point3 p) const;
    Point3 World(Point3 q) const;
    bool Contains(Point3 p) const;
    // Exact cavity volume (m³) below a horizontal plane, and the static
    // spill threshold at the lowest lip. These do not modify particles.
    double VolumeBelow(double worldZ) const;
    double RetentionLimit() const;
    bool Project(Point3& p,double radius) const override;
    WallSample SupportAt(Point3 p,double spacing) const override;
private:
    Point3 Rotate(Point3 q) const;
    VesselGeometry shape;
    Point3 centre;
    double c=1,s=0;
};
}
