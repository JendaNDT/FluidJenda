#pragma once
#include "FluidJenda/Immersion.h"

namespace FluidJenda {

// Origin at the centre of the opening. A positive angle lowers the +X rim.
// Prescribe a pose per substep. Keep changes in wall position small compared
// with the particle radius. Like Step(), contact is discrete, not swept.
class FLUIDJENDACORE_API OpenVessel final : public ParticleBoundary {
public:
    // Sphere keeps the original radius above the rim. Flush places the
    // crest of the centre constraint on the geometric plane of the opening.
    // FlushPressure additionally offsets the wall density approximation.
    enum class Rim { Sphere, Flush, FlushPressure };
    // Contact transmits exterior pressure through the hard centre constraint
    // alone. The cavity still uses the wall density integral in all modes.
    // HalfKernel is an experimental partial density correction. Scale
    // both the kernel integral and its gradient, never the final force.
    enum class Exterior { Kernel, Contact, HalfKernel };
    bool Set(VesselGeometry vessel, Point3 rimCentre, double radians, Rim edge=Rim::Sphere,
             Exterior outside=Exterior::Kernel);
    // After Set, prescribe the rigid velocity field for tangential shear.
    // The reference point travels at velocity and the pitch rate is rad/s.
    void SetMotion(Point3 reference,Point3 velocity,double pitchRate) {
        pivot=reference;linear=velocity;omega=pitchRate;
    }
    ViscousWall ShearAt(Point3 p,double spacing) const override;
    Point3 Local(Point3 p) const;
    Point3 World(Point3 q) const;
    bool Contains(Point3 p) const;
    // Exact cavity volume (m³) below a horizontal plane, and the static
    // spill threshold at the lowest lip. These do not modify particles.
    double VolumeBelow(double worldZ) const;
    // Submerged volume of the outer box (m³), including the cavity.
    // The volume of submerged solid alone is EnvelopeBelow - VolumeBelow.
    double EnvelopeBelow(double worldZ) const;
    double RetentionLimit() const;
    bool Project(Point3& p,double radius) const override;
    WallSample SupportAt(Point3 p,double spacing) const override;
private:
    Point3 Rotate(Point3 q) const;
    Rim rim=Rim::Sphere;
    Exterior exterior=Exterior::Kernel;
    VesselGeometry shape;
    Point3 centre,pivot,linear;
    double omega=0;
    double c=1,s=0;
};
}
