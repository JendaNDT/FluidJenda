#pragma once
#include "FluidJenda/OpenVessel.h"

namespace FluidJenda {

// Scalar first. Unit quaternion maps vessel axes to world axes.
struct FLUIDJENDACORE_API VesselRotation {
    double w=1,x=0,y=0,z=0;
    static VesselRotation Vector(Point3 radians);
    VesselRotation operator*(VesselRotation rhs) const;
    Point3 Rotate(Point3 local) const;
    Point3 Inverse(Point3 world) const;
    bool Normalize();
};

struct FreeReading {
    Point3 centre,velocity,angularMomentum,omega; // dry COM, all world space
    VesselRotation rotation;
    Point3 waterImpulse,waterAngularImpulse;
    Point3 contactImpulse,contactAngularImpulse;
};

// A rigid shell with three translations and three rotations. One-way
// normal constraints against the box, with zero restitution and friction.
// A raised, water-permeable support plane may be specified above the bed.
class FLUIDJENDACORE_API FreeVessel final : public ParticleBoundary {
public:
    bool Start(VesselGeometry shape,Point3 centre,VesselRotation rotation={},
               Point3 velocity={},Point3 omega={},double deckAboveBed=0,
               OpenVessel::Exterior outside=OpenVessel::Exterior::Kernel);
    bool Step(ParticleLiquid& water,double dt);
    const FreeReading& Read() const { return state; }
    double CentreDepth() const { return depth; }
    Point3 World(Point3 local) const; // local origin at the opening
    Point3 Local(Point3 world) const;
    bool Contains(Point3 world) const;
    bool Project(Point3& world,double radius) const override;
    ViscousWall ShearAt(Point3 p,double spacing) const override;
    WallSample SupportAt(Point3 world,double spacing) const override;
private:
    Point3 InverseInertia(Point3 momentum) const;
    bool Drift(double dt,Point3 lo,Point3 hi);
    void Solve(Point3 lo,Point3 hi,double dt,Point3& velocity,Point3& momentum,
               Point3& impulse,Point3& torque) const;
    FreeReading state;
    VesselGeometry shape;
    OpenVessel local;
    double depth=0,transverse=0,axial=0,reach=0,deck=0;
};
}
