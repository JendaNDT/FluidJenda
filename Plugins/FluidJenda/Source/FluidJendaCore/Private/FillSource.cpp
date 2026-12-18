#include "FluidJenda/FillSource.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
bool FillSource::Start(double amount,double flow,FluidMaterial fluid)
{
    if (!(amount>0 && flow>0 && std::isfinite(amount+flow))) return false;
    material=fluid;
    capacity=amount;rate=flow;metered=delivered=0;next=0;
    return true;
}

bool FillSource::Advance(ParticleLiquid& water,const FloatingVessel& body,double dt)
{
    if (!FluidInteraction{material,water.Material()}.CanTransfer()) return false;
    const auto& g=body.Geometry();
    const auto& cup=body.Boundary();
    const double d=water.Spacing(),unit=d*d*d;
    if (!(rate>0 && body.Inertia()>0 && dt>0 && std::isfinite(dt) &&
          g.width>=4*d && g.depth>=2*d && std::abs(body.Read().angle)<1.4)) return false;
    metered=std::min(capacity,metered+dt*rate);
    // Stagger the injection sites so repeated drops cannot form symmetric
    // columns. Choose the lowest available surface in the central area.
    const double extent=.5*g.width-1.25*d;
    while (Pending()>=unit*(1.-1.e-10)) {
        Point3 best{0,0,0};
        for (int j=0;j<12;++j) {
            const double n=double(next++%1000000+1);
            Point3 site{extent*(2*std::fmod(n*.7548776662466927,1.)-1),
                        extent*(2*std::fmod(n*.5698402909980532,1.)-1),0};
            site.z=-g.depth+.55*d;
            for (const auto& p:water.Particles()) {
                const auto q=cup.Local(p.position);
                const double dx=q.x-site.x,dy=q.y-site.y;
                const double r=d*d-dx*dx-dy*dy;
                if (r>0) site.z=std::max(site.z,q.z+std::sqrt(r));
            }
            if (site.z<best.z) best=site;
        }
        const bool added=best.z<=-.5*d && water.Inject({cup.World(best),{}},&cup);
        if (!added) break;
        delivered=std::min(metered,delivered+unit);
    }
    return true;
}
}
