#pragma once
#include "FluidJenda/SurfaceWaves.h"
#include "FluidJenda/FreeVessel.h"

namespace FluidJenda {

// One vertical guide and, optionally, one independent horizontal tow rail.
// Pool depth is the fill level with all bodies removed. All dimensions in SI.
struct TankSetup {
    WavePool pool{.9,.6,.12,32,22};
    double rim=.25;
    double x=.45,y=.30;
    double side=.06,height=.04,draft=.02;
    double offset=.004,speed=0,damper=.85;
    bool sphere=false,feedback=true;
    double radius=.024,stoneDensity=2600;
    bool hull=false;
    double hullX=.16,hullY=.255,hullSpeed=.45,hullMass=.18,resistance=.35;
};

struct TankReading {
    double time=0,z=0,v=0,level=0,displaced=0; // centre z, spatial mean level, total excluded m³
    double hullX=0,hullSpeed=0;
    double verticalForce=0,dragX=0,driveWork=0,bedImpulse=0;
    double waveJ=0,totalJ=0,viscousJ=0,contactJ=0,bedLossJ=0;
    double workError=0,impulseError=0;
    bool resting=false;
};

class FLUIDJENDACORE_API BodyTank {
public:
    // The initial field may carry a v58 impact. Its clock and modes are retained.
    bool Start(const TankSetup& setup,const SurfaceWaves* initial=nullptr);
    // Keep the prescribed starting velocity while towing. Release with tow=false.
    // Atomic on refusal. Restarting a motor after release is not supported.
    bool Step(double dt,bool tow=false);
    const TankReading& Read() const { return state; }
    const SurfaceWaves& Waves() const { return waves; }
    double Mass() const { return mass; }
    double WaterVolume() const { return area*cfg.pool.depth; }
    // Equilibrium displacement for a sphere at a prescribed centre, including
    // feedback from the rise of the mean level. Also used for extraction tests.
    static bool SphereLevel(const TankSetup& s,double centre,double& level);
private:
    friend class RegionCodec;
    struct Port { double lift=0,surge=0,invMass=0; };
    TankSetup cfg;
    TankReading state;
    SurfaceWaves waves;
    std::vector<Port> basis;
    double mass=0,area=0,reference=0,spring=0;
    bool released=false;
    double Potential(double z) const;
    bool Measure(TankReading& r,const SurfaceWaves& field) const;
};

// Quasi-static placement/removal in a wet basin at rest. Each edit gives
// the new absolute bed including the submerged obstacle. No change on failure.
FLUIDJENDACORE_API bool SetSubmergedBed(Flow& grid,const std::vector<BedEdit>& changes,double rim);

// Independent quadrature for closed box hulls. Do not combine with the
// particle boundary forces of FreeVessel on the same degrees of freedom.
struct HullLoad {
    Point3 force{},torque{},reaction{},reactionMoment{};
    double volume=0,workRate=0;
};
FLUIDJENDACORE_API bool SampleHull(const SurfaceWaves& field,double level,const FreeReading& pose,
                                  Point3 size,double damping,HullLoad& result);
}
