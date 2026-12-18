#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
double dot(Point3 a,Point3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
constexpr double radius2=ParticleLiquid::Support*ParticleLiquid::Support;
// For v_x(z), sum w(r) n_x^2 (dz/d)^2 over the three lattice shells.
// Axial neighbours contribute zero. The second derivative carries a 1/2.
constexpr double momentXZ=2*(1-2/radius2)+(8./3)*(1-3/radius2);
}

bool ParticleLiquid::Diffuse(double dt,const ParticleBoundary* wall,Point3& reaction,
                             Point3& moment,double& positive)
{
    const double d=cfg.spacing, diffusion=cfg.material.KinematicViscosityM2s()*dt/(d*d);
    if (diffusion==0) return true;
    if (!std::isfinite(diffusion) || !Neighbours()) return false;
    // Reuse the hash and the pressure buffers after the last projection.
    // rho now holds the dimensionless sum of incident weights.
    for (auto& a:work) a.rho=0;
    for (auto& p:pairs) {
        const auto r=next[p.i].position-next[p.j].position;
        const double r2=r.SquaredLength();
        p.push=r*(1./std::sqrt(r2));
        p.weight=std::max(0.,1.-r2/(d*d*radius2))*2/momentXZ;
        work[p.i].rho+=p.weight;
        work[p.j].rho+=p.weight;
    }
    double degree=0;
    if (wall) shear.resize(next.size());
    for (std::size_t i=0;i<next.size();++i) {
        if (wall) {
            auto& w=shear[i];
            w=wall->ShearAt(next[i].position,d);
            const double n2=w.normal.SquaredLength();
            if (!(w.distance>=0 && std::isfinite(w.distance) &&
                  std::isfinite(w.velocity.SquaredLength()) &&
                  (n2==0 || std::abs(n2-1.)<1.e-8))) return false;
            // A stationary ghost at half a spacing gives weight two.
            // Taper continuously to zero at 1.5 spacings.
            w.distance=n2==0?0:std::max(0.,3.-2*w.distance/d);
            work[i].rho+=w.distance;
        }
        degree=std::max(degree,work[i].rho);
    }
    // The projected graph Laplacian is positive semidefinite with
    // eigenvalues <= 2*degree. Bound each explicit substep before casting.
    const double count=std::ceil(diffusion*degree/.9);
    if (!(count<=256)) return false; // caller can retry with a shorter step
    if (count==0) return true;
    const double k=diffusion/count;
    for (int step=0;step<static_cast<int>(count);++step) {
        for (auto& a:work) a.offset={};
        for (const auto& p:pairs) {
            // Central, equal and opposite impulses preserve angular as well
            // as linear momentum and vanish for rigid-body rotation.
            const auto dv=next[p.j].velocity-next[p.i].velocity;
            const auto change=p.push*(k*p.weight*dot(dv,p.push));
            work[p.i].offset=work[p.i].offset+change;
            work[p.j].offset=work[p.j].offset-change;
        }
        for (std::size_t i=0;i<next.size();++i) {
            auto& a=next[i];
            if (wall && shear[i].distance>0) {
                const auto& w=shear[i];
                const auto slip=w.velocity-a.velocity;
                const auto dv=(slip-w.normal*dot(slip,w.normal))*(k*w.distance);
                work[i].offset=work[i].offset+dv;
                // Same units as the pressure/contact corrections in Step.
                const auto b=dv*(-dt),r=a.position-cfg.lower;
                reaction=reaction+b;
                positive+=std::max(0.,b.z);
                moment=moment+Point3{r.y*b.z-r.z*b.y,r.z*b.x-r.x*b.z,r.x*b.y-r.y*b.x};
            }
            a.velocity=a.velocity+work[i].offset;
            if (!std::isfinite(a.velocity.SquaredLength())) return false;
        }
    }
    return true;
}
}
