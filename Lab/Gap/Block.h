#pragma once
#include "../Free/Tank.h"
#include "FluidJenda/OpenVessel.h"

namespace Basin {
constexpr double mass=2.356; // kg, v34 shell + 756 ml sealed inside
// A sealed box. Reflect the upper half to reuse exactly the v34 underside
// contact and exterior kernel on both faces. The unused opening is at least
// 35 mm from this half, outside the 18 mm kernel. Points inside the solid
// are rejected if projection does not clear the box.
struct Block final : ParticleBoundary {
    OpenVessel lower;
    double mid=0;
    int supportPercent=50;
    bool place(double gap,double massKg=mass) {
        mid=gap+.045;
        return lower.Set({.12,.01,.015,.08,massKg},{.165,.135,gap+.09},0,
                         OpenVessel::Rim::Sphere,OpenVessel::Exterior::HalfKernel);
    }
    bool Project(Point3& p,double r) const override {
        const bool flip=p.z>mid;
        Point3 q=p;
        if (flip) q.z=2*mid-p.z;
        const double before=q.z;
        if (!lower.Project(q,r)) return false;
        if (flip) q.z=q.z==before?p.z:2*mid-q.z;
        p=q;
        return true;
    }
    WallSample SupportAt(Point3 p,double d) const override {
        const bool flip=p.z>mid;
        if (flip) p.z=2*mid-p.z;
        if (!supportPercent) return {};
        auto sample=lower.SupportAt(p,d);
        // HalfKernel already applies 50% to the exterior wall integral.
        const double ratio=supportPercent/50.;
        sample.density*=ratio;
        sample.push=sample.push*ratio;
        if (flip) sample.push.z=-sample.push.z;
        return sample;
    }
};

inline ParticleSettings blockSettings(int radius) {
    ParticleSettings s;
    s.contactRadius=.01*radius;
    s.spacing=.01;s.upper={.33,.27,.36};
    s.mirrorWalls=true;s.smoothingHz=480;
    return s;
}
}
