#pragma once
#include "FluidJenda/Region.h"
#include <cstdlib>
#include <iostream>

namespace Operations {
using namespace FluidJenda;
inline void check(bool valid,const char* why)
{
    if (!valid) { std::cerr<<why<<'\n';std::exit(1); }
}
inline Region pool(int modes=24)
{
    Region s;
    s.map=610;s.id=42;s.layer=3;s.origin={1,2,7};
    s.grid=std::make_unique<Flow>(30,20,.03);
    for (auto& c:s.grid->cells) c.water.h=.12;
    s.waves.emplace();
    check(s.waves->Reset({.9,.6,.12,modes,modes*2/3}),"pool init");
    s.detail.nearX=modes;s.detail.nearY=modes*2/3;
    s.detail.farX=modes/2;s.detail.farY=modes/3;
    return s;
}
inline Region rain(int modes=24,int rate=600)
{
    auto s=pool(modes);
    ParticleSettings cfg;
    cfg.spacing=.01;cfg.upper={.91,.61,.4};
    s.drops.emplace();
    check(s.drops->Prepare(cfg) && s.QueueDrop({{.275,.305,.3248},{}},0) &&
          s.QueueDrop({{.625,.305,.1748},{}},rate),"flight init");
    return s;
}
inline Region boat(int modes=24)
{
    TankSetup c;
    c.pool.modesX=modes;c.pool.modesY=modes*2/3;c.offset=0;c.y=.39;
    c.hull=true;c.hullSpeed=.3;
    Region s;
    s.map=611;s.id=43;s.layer=3;
    s.tank.emplace();check(s.tank->Start(c),"boat init");
    return s;
}
}
