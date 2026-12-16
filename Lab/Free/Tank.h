#pragma once
#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <utility>
#include <vector>

namespace Basin {
using namespace FluidJenda;
constexpr double rad=.017453292519943295;
// Tank, initially level, with an optional 150 mm square cutout.
inline bool bath(ParticleLiquid& water,int mm,bool cut,double contactRadius=.48)
{
    if (mm!=10 && mm!=15) return false;
    ParticleSettings s;
    s.contactRadius=contactRadius;
    s.spacing=.001*mm;s.upper={.33,.27,.36};
    s.mirrorWalls=true;s.smoothingHz=480;
    std::vector<LiquidParticle> samples;
    for (int k=0;k<120/mm;++k)
    for (int j=0;j<270/mm;++j)
    for (int i=0;i<330/mm;++i) {
        const Point3 p=Point3{i+.5,j+.5,k+.5}*s.spacing;
        if (cut && p.z>.06 && std::abs(p.x-.165)<.075 && std::abs(p.y-.135)<.075) continue;
        samples.push_back({p,{}});
    }
    return water.Reset(s,std::move(samples));
}
inline void word(std::ostream& f,int n)
{
    f.put(char(n&255));f.put(char((n>>8)&255));
}
inline void slice(std::ostream& f,const ParticleLiquid& water,std::size_t bathSize)
{
    std::size_t i=0;
    for (const auto& a:water.Particles()) {
        auto p=a.position;
        if (std::abs(p.y-.135)<=.015001) {
            word(f,int(std::lround(10000*p.x))|(i<bathSize?0:8192));
            word(f,int(std::lround(10000*p.z)));
            f.put(char(std::lround((p.y-.12)*8000)));
        }
        ++i;
    }
    word(f,65535);
}
}
