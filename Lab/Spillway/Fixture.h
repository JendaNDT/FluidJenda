#pragma once
#include "FluidJenda/Region.h"
#include <cstdlib>
#include <iostream>
#include <cmath>

namespace SpillTest {
using namespace FluidJenda;
inline void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
struct Rig {
    Region top,pool;
    int factor,hz;
    double initial;
    explicit Rig(int resolution=1,int rate=1200):factor(resolution),hz(rate) {
        top.id=17;pool.id=18;top.map=pool.map=6101;
        top.origin={.04,.09,.54};
        top.grid=std::make_unique<Flow>(1,1,.12);
        top.grid->cells[0].water={.05,.05*.61,0};
        pool.grid=std::make_unique<Flow>(30*factor,10*factor,.03/factor);
        for (auto& c:pool.grid->cells) c.water={.30,.30*.11,0};
        pool.waves.emplace();
        check(pool.waves->Reset({.9,.30,.30,24*factor,8*factor}),"waves");
        pool.drops.emplace();
        ParticleSettings settings;
        settings.spacing=.01/factor;
        settings.lower={.06,.08,.23};settings.upper={.60,.22,.62};
        settings.physicalViscosity=true;settings.capillarity.tensionNm=.072;
        check(pool.drops->Prepare(settings),"stream");
        pool.foam.emplace();
        check(pool.foam->Reset(*pool.grid),"foam");
        initial=top.Volume()+pool.Volume();
    }
    std::vector<Point3> sites() const {
        std::vector<Point3> result;
        if (pool.tick<std::uint64_t(3*hz/2) && pool.tick%(hz/(60*factor))==0) {
            for (int j=0;j<factor;++j) for (int k=0;k<factor;++k)
                result.push_back({.159,.145+(j+.5)*.01/factor,.565+(k+.5)*.01/factor});
        }
        return result;
    }
    void step() {
        if (!pool.StepSpillway(top,sites(),1./hz)) {
            std::cerr<<"rejected tick "<<pool.tick<<" at "<<hz<<" Hz, spacing "<<pool.drops->Spacing()<<'\n';
            std::exit(1);
        }
        check(std::abs(top.Volume()+pool.Volume()-initial)<1.e-11,"volume");
    }
};
}
