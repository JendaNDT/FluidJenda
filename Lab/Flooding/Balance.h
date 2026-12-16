#pragma once
#include "FluidJenda/FloatingVessel.h"
#include <cmath>
#include <ostream>
#include <vector>

namespace Flooding {
// Diagnostics for the 10 mm tank (one particle = 1 ml). A transition is
// counted at the accepted substep, even if it is reversed before the next
// 60 Hz frame. Newly injected samples are initial contents, not ingress.
struct Balance {
    std::vector<unsigned char> last;
    int entered=0, left=0, central=0, far=0;
    double sumZ=0, rms2=0;

    static void header(std::ostream& out) {
        out<<",entered_ml,left_ml,central_ml,far_ml,far_mean_z_mm,rms_mm_s,velocity_mm_s";
    }

    void mark(std::size_t id,bool inside) {
        if (id==last.size()) last.push_back(inside);
        else if (last[id]!=inside) {
            if (inside) ++entered;
            else ++left;
            last[id]=inside;
        }
    }

    void measure(std::ostream& out,const FluidJenda::ParticleLiquid& water,
                 const FluidJenda::FloatingVessel& body) {
        central=far=0;
        sumZ=rms2=0;
        const auto& cup=body.Boundary();
        const auto base=cup.World({0,0,-.09});
        for (const auto& a:water.Particles()) {
            const auto p=a.position;
            const double x=std::abs(p.x-base.x),y=std::abs(p.y-base.y);
            // Vertical prism of 100 x 100 mm below the centre of the base.
            if (x<.05 && y<.05 && cup.Local(p).z<=-.09) ++central;
            // Fixed perimeter band of the tank outside the moving vessel.
            if (std::abs(p.x-.165)>.105 || std::abs(p.y-.135)>.105) {
                ++far;
                sumZ+=p.z;
            }
            rms2+=a.velocity.SquaredLength();
        }
        out<<','<<entered<<','<<left<<','<<central<<','<<far<<','<<1000*sumZ/far
           <<','<<1000*std::sqrt(rms2/water.Particles().size())<<','<<body.Read().velocity*1000;
        entered=left=0;
    }
};
}
