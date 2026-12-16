#pragma once
#include "../Free/Tank.h"

namespace Dwell {
// All counts are for the complete 150 mm footprint. The lateral current
// is positive outwards. A small net flux need not imply a small RMS speed.
struct Layer {
    double squared=0,vertical=0,outward=0;
    int lower=0,upper=0,onBlock=0,onFloor=0;
    void add(const FluidJenda::LiquidParticle& a,double gap,double radius) {
        const auto p=a.position,v=a.velocity;
        squared+=v.SquaredLength();
        vertical+=v.z*v.z;
        const double x=p.x-.165,y=p.y-.135,r=std::sqrt(x*x+y*y);
        if (r>1.e-12) outward+=(v.x*x+v.y*y)/r;
        if (p.z<.5*gap) ++lower; else ++upper;
        if (gap-p.z<=radius+1.e-9) ++onBlock;
        if (p.z<=.0048+1.e-9) ++onFloor;
    }
    void write(std::ostream& out) const {
        const int n=lower+upper;
        out<<','<<1000*std::sqrt(squared/n)<<','<<1000*std::sqrt(vertical/n)
           <<','<<1000*outward/n<<','<<lower<<','<<upper<<','<<onBlock<<','<<onFloor;
    }
};

// One lattice spacing around the midplane, positions in 0.1 mm.
inline void section(std::ostream& out,const FluidJenda::ParticleLiquid& water) {
    for (const auto& a:water.Particles()) {
        const auto p=a.position;
        if (std::abs(p.y-.135)>.005) continue;
        Basin::word(out,int(std::lround(10000*p.x)));
        Basin::word(out,int(std::lround(10000*p.z)));
    }
    Basin::word(out,65535);
}
}
