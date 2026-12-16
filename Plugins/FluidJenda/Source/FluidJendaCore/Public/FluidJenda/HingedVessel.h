#pragma once
#include "FluidJenda/OpenVessel.h"

namespace FluidJenda {

// Horizontal Y axis through the vessel's centreline. All values in SI.
// The optional coaxial inertia is balanced and has no gravity torque.
struct HingeSettings {
    Point3 pivot{.30,.12,.27};
    double belowRim=.06;       // m in the vessel's local frame
    double extraInertia=.004;  // kg m²
    double damping=.012;       // N m per rad/s
    OpenVessel::Rim edge=OpenVessel::Rim::Flush;
};

struct HingeReading {
    double angle=0, speed=0; // rad, rad/s
    double waterTorque=0, weightTorque=0, bearingTorque=0, driveTorque=0; // N m
    bool released=false;
};

// Uniform hollow vessel on a fixed axle. The fluid contributes impulses,
// never an additional lumped mass. Each call also advances the fluid.
// Explicit partitioned coupling. Keep steps small and check convergence
// when reducing inertia or driving a large mass of water.
class FLUIDJENDACORE_API HingedVessel {
public:
    bool Start(VesselGeometry vessel,HingeSettings mount,double angle=0,double speed=0);
    // Signed external torque is reported for the prescribed motion.
    bool Drive(ParticleLiquid& water,double dt,double endAngle);
    // The torque from this interval changes the next interval's pose.
    bool Release(ParticleLiquid& water,double dt);
    const HingeReading& Read() const { return state; }
    const OpenVessel& Boundary() const { return cup; }
    double Inertia() const { return inertia; }
    double CentreDepth() const { return depth; }
private:
    bool Advance(ParticleLiquid& water,double dt,double angle,bool released);
    HingeSettings hinge;
    VesselGeometry shape;
    HingeReading state;
    OpenVessel cup;
    double inertia=0,depth=0,reach=0;
};
}
