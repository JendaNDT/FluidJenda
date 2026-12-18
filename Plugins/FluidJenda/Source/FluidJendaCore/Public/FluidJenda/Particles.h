#pragma once
#include "FluidJenda/Capillarity.h"
#include <cstddef>
#include <vector>

namespace FluidJenda {

struct Point3 {
    double x=0, y=0, z=0;
    Point3 operator+(Point3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Point3 operator-(Point3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Point3 operator*(double k) const { return {k*x,k*y,k*z}; }
    double SquaredLength() const { return x*x+y*y+z*z; }
};

struct LiquidParticle {
    Point3 position;  // m
    Point3 velocity;  // m/s
};

// Dimensionless, symmetric correction per Jacobi iteration. The two samples
// each move apart by at most half the spacing deficit.
struct PairSeparation {
    double strength=.42; // [0, .5], zero disables only the pair correction
    double distance=.9;  // (0, 1], in lattice spacings
    bool Valid() const { return strength>=0 && strength<=.5 && distance>0 && distance<=1; }
};

struct ParticleSettings {
    Point3 lower{0,0,0}, upper{1,1,1};
    Point3 gravity{0,0,-9.81};
    double spacing=.05;    // m, volume per sample = spacing cubed
    double smoothing=.075; // symmetric XSPH velocity averaging per step [0,1]
    int iterations=4;
    // Reflect density support across the six axis-aligned box faces.
    // Extra geometry supplied by ParticleBoundary is not reflected.
    bool mirrorWalls=false;
    // Optional XSPH reference frequency. Zero preserves per-step smoothing.
    // With a positive rate, smoothing is specified per reference interval.
    double smoothingHz=0;
    PairSeparation separation;
    // Effective sample radius in spacings for extra contacts and transfers.
    // The closed domain box retains its own clearance of 0.48 spacings.
    double contactRadius=.48;
    FluidMaterial material{};
    // Newtonian shear diffusion. Replaces XSPH when enabled, including at mu=0.
    bool physicalViscosity=false;
    Capillarity capillarity{};
};

// Analytic contribution of immobile (during this solve) material to a
// compression constraint. Poly6 weight and negative gradient in lattice units.
struct WallSample {
    double density=0;
    Point3 push;
};

// Nearest solid face for tangential momentum exchange. SI units.
// Supply a unit normal and rigid velocity evaluated at the sample. A zero normal
// means free slip. The domain box itself is free slip.
struct ViscousWall {
    Point3 normal{},velocity{};
    double distance=0;
};

// Optional additional contact constraint, applied inside a closed box.
// Project a centre onto the admissible region. Return false on failure.
struct ParticleBoundary {
    virtual ViscousWall ShearAt(Point3, double) const { return {}; }
    virtual WallSample SupportAt(Point3, double) const { return {}; }
    virtual ~ParticleBoundary() = default;
    virtual bool Project(Point3& centre, double radius) const = 0;
};

// Small, closed 3D domains. SI units, equal mass, stable particle ordering.
// A failed Reset or Step leaves both the clock and the particles unchanged.
class FLUIDJENDACORE_API ParticleLiquid {
public:
    // Configure an empty domain for a subsequent SurfaceExchange.
    bool Prepare(const ParticleSettings& settings);
    // Append one externally supplied quantum without resetting time or reordering.
    bool Inject(LiquidParticle particle,const ParticleBoundary* wall=nullptr);
    // Change only pair separation, preserving particle state and simulation time.
    bool SetSeparation(PairSeparation rule) {
        if (!rule.Valid()) return false;
        cfg.separation=rule;
        return true;
    }
    // Explicit intervention for paired experiments. Preserve positions,
    // ordering, time, settings and the previous step's impulse diagnostics.
    void ZeroVelocities() {
        for (auto& sample : state) sample.velocity = {};
    }
    double Spacing() const { return cfg.spacing; }
    Point3 Gravity() const { return cfg.gravity; }
    Point3 Lower() const { return cfg.lower; }
    Point3 Upper() const { return cfg.upper; }
    bool Reset(const ParticleSettings& settings, std::vector<LiquidParticle> particles);
    // One substep. Reduce dt on excessive displacement (half a spacing).
    bool Step(double dt, const ParticleBoundary* boundary=nullptr);
    const std::vector<LiquidParticle>& Particles() const { return state; }
    // Impulse on the optional boundary, in N s, for the last accepted step.
    // Includes pressure, viscous shear and contact projection, excluding the domain box.
    Point3 BoundaryImpulse() const { return impulse; }
    // Part of BoundaryImpulse from boundary density support. The remainder
    // is the reaction from projecting particle centres out of solid material.
    Point3 BoundaryDensityImpulse() const { return densityImpulse; }
    // Sum of positive vertical contributions on the boundary, before
    // cancellation with downward impulses. For a level solid box these
    // come from the underside (including rounded contact at its edges).
    double UpwardImpulse() const { return upward; }
    double UpwardDensityImpulse() const { return upwardDensity; }
    // Integrated torque on the optional boundary, about a world-space
    // reference, in N m s. Includes the distribution of contact forces.
    Point3 BoundaryAngularImpulse(Point3 reference) const;
    double Time() const { return elapsed; }
    double Volume() const { return state.size()*cfg.spacing*cfg.spacing*cfg.spacing; }
    FluidMaterial Material() const { return cfg.material; }
    double MassKg() const { return Material().MassKg(Volume()); }
    double ContactRadius() const { return cfg.contactRadius*cfg.spacing; }
    static constexpr double Support = 1.8; // in particle spacings
private:
    friend class RegionCodec;
    friend class Region;
    friend class SurfaceExchange;
    friend class Immersion;
    bool Configure(const ParticleSettings& settings, std::vector<LiquidParticle> particles);
    void ResizeWork();
    struct Image { int i,j; Point3 push; int axes; };
    std::vector<Image> images;
    bool AddImages(int i,int j,Point3 delta,Point3 fromLow,Point3 fromHigh);
    struct Pair { int i,j; Point3 push; double weight; };
    struct Work { Point3 sum,offset; double rho=1, squared=0, multiplier=0; };
    ParticleSettings cfg;
    int nx=0, ny=0, nz=0;
    double elapsed=0;
    std::vector<LiquidParticle> state, next;
    std::vector<Work> work;
    std::vector<int> head, link;
    std::vector<Pair> pairs;
    bool Constrain(Point3& centre, const ParticleBoundary* boundary) const;
    bool Neighbours();
    Point3 impulse,angularImpulse,densityImpulse;
    double upward=0, upwardDensity=0;
    std::vector<Point3> wallPush;
    std::vector<ViscousWall> shear;
    bool CapillaryKick(double dt);
    bool Diffuse(double dt,const ParticleBoundary* wall,Point3& reaction,
                 Point3& moment,double& positive);
};
}
