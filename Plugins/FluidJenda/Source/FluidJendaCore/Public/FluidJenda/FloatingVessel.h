#pragma once
#include "FluidJenda/OpenVessel.h"

namespace FluidJenda {

struct FloatReading {
    Point3 centre;                 // dry centre of mass, m
    double velocity=0;             // vertical, m/s
    double angle=0, speed=0;       // pitch about Y, rad and rad/s
    double supportForce=0, supportTorque=0; // numerical clearance constraint, N and N m
    double waterForce=0, waterTorque=0; // N, N m over the last substep
};

// A vertical guide through the dry centre of mass constrains X and Y,
// leaving heave and pitch free. All fluid, even in the cavity, is explicit.
class FLUIDJENDACORE_API FloatingVessel {
public:
    bool Start(VesselGeometry vessel,Point3 centre,double angle=0,
               double velocity=0,double speed=0,OpenVessel::Rim edge=OpenVessel::Rim::Flush,
               OpenVessel::Exterior outside=OpenVessel::Exterior::Kernel);
    // Advances the particles too. Retry with a shorter step on excessive
    // travel. Body contact with the domain box is unsupported and rejected.
    // Optional unilateral stop reserves a full particle spacing above
    // the floor. Report its impulse separately from the water reaction.
    bool Step(ParticleLiquid& water,double dt,bool reserveLayer=false);
    const FloatReading& Read() const { return state; }
    const OpenVessel& Boundary() const { return cup; }
    double Inertia() const { return inertia; }
    double CentreDepth() const { return depth; }
    const VesselGeometry& Geometry() const { return shape; }
private:
    VesselGeometry shape;
    FloatReading state;
    OpenVessel cup;
    OpenVessel::Rim rim=OpenVessel::Rim::Flush;
    OpenVessel::Exterior exterior=OpenVessel::Exterior::Kernel;
    double inertia=0,depth=0,reach=0;
};
}
