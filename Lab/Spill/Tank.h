#pragma once
#include "FluidJenda/HingedVessel.h"
#include <cmath>

namespace Spill {
using namespace FluidJenda;
constexpr double rad=.017453292519943295;
inline bool inCup(Point3 q)
{
    return q.z< -1.e-10 && q.z>=-.13 && std::abs(q.x)<=.05 && std::abs(q.y)<=.05;
}
inline bool seed(const OpenVessel& cup,ParticleLiquid& liquid,int mm,int ml,double smoothingHz=0)
{
    if ((mm!=10 && mm!=5) || ml<0 || ml>1200 || ml%100) return false;
    ParticleSettings s;
    s.spacing=.001*mm;
    s.mirrorWalls=true;
    s.smoothingHz=smoothingHz;
    s.upper={.60,.24,.50};
    const int n=100/mm;
    std::vector<LiquidParticle> samples;
    for (int k=0;k<ml/(10*mm);++k)
    for (int j=0;j<n;++j)
    for (int i=0;i<n;++i) {
        const Point3 p{(i+.5)*s.spacing-.05,(j+.5)*s.spacing-.05,(k+.5)*s.spacing-.13};
        samples.push_back({cup.World(p),{}});
    }
    return ml==0 ? liquid.Prepare(s) : liquid.Reset(s,samples);
}
}
