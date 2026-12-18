#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
constexpr double pi=3.141592653589793;
constexpr double h2=ParticleLiquid::Support*ParticleLiquid::Support;
// Missing-bond energy across a planar cut, in the continuum limit:
// sigma = (pi/2) C sigma integral_0^H r^3 (1-r^2/H^2)^2 dr.
constexpr double strength=48./(pi*h2*h2);
}

bool EquilibriumCap(double volumeM3,Capillarity surface,SphericalCap& out)
{
    if (!surface.Valid() || !surface.wetFloor || !(surface.tensionNm>0) ||
        !(volumeM3>0 && std::isfinite(volumeM3))) return false;
    const double theta=surface.contactAngleDeg*pi/180.,s=std::sin(theta*.5);
    const double f=2*s*s;
    const double radius=std::cbrt(volumeM3/(pi*f*f*(3-f)/3));
    const SphericalCap cap{radius*std::sin(theta),radius*f,radius,2*surface.tensionNm/radius};
    if (!(cap.baseRadius>0 && cap.height>0 && cap.pressurePa>0 &&
          std::isfinite(cap.Volume()+cap.pressurePa))) return false;
    out=cap;
    return true;
}

bool ParticleLiquid::CapillaryKick(double dt)
{
    const auto surface=cfg.capillarity;
    const double d=cfg.spacing;
    if (dt>surface.StepLimit(d,cfg.material)) return false;
    next=state;
    if (!Neighbours()) return false;
    // Use the *current* configuration. Accumulate velocity changes in the
    // pressure scratch buffer, then let the ordinary projection handle contact.
    const double scale=strength*surface.tensionNm*dt/(cfg.material.DensityKgM3()*d*d);
    if (!std::isfinite(scale)) return false;
    for (auto& a:work) a.sum={};
    for (const auto& pair:pairs) {
        const auto r=(state[pair.j].position-state[pair.i].position)*(1./d);
        const auto dv=r*(scale*4/h2*std::max(0.,1.-r.SquaredLength()/h2));
        work[pair.i].sum=work[pair.i].sum+dv;
        work[pair.j].sum=work[pair.j].sum-dv;
    }
    if (surface.wetFloor) {
        // Integrate the same potential over a solid half-space. Young-Dupre
        // work of adhesion = sigma*(1+cos theta). The floor is external.
        const double adhesion=.5*(1+std::cos(surface.contactAngleDeg*pi/180.));
        for (std::size_t i=0;i<state.size();++i) {
            const double z=(state[i].position.z-cfg.lower.z)/d;
            const double u=std::max(0.,1.-z*z/h2);
            work[i].sum.z-=scale*adhesion*pi*h2/3*u*u*u;
        }
    }
    return true;
}
}
