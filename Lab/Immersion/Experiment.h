#pragma once
#include "Tank.h"
#include "../Hybrid/Carry.h"

namespace Dip {
struct Experiment {
    Tank tank;
    Motion motion;
    bool release=false,returning=false;
    int end=0;
    ParticleLiquid drops;
    SurfaceExchange transfer;
    int pourTicks=0;
    double amount=0,landed=0,angle=0;
    bool Begin(Motion path,bool letGo) {
        if (!(path.low>=.16 && path.low<=.30 && path.travel>=.7 && path.travel<=3 &&
              path.dwell>=0 && path.dwell<=3)) return false;
        motion=path;
        release=letGo;
        returning=false;
        angle=amount=landed=0;
        pourTicks=0;
        drops=ParticleLiquid{};
        end=static_cast<int>(std::lround(Hz*(release?Start+path.travel+path.dwell+6.:path.End())));
        return tank.Reset();
    }
    bool Free() const {
        return release && tank.tick>std::lround((Start+motion.travel+motion.dwell)*Hz);
    }
    bool DipStep() {
        if (returning || tank.tick>=end) return false;
        const double t=double(tank.tick+1)/Hz;
        const bool free=release && tank.tick+1>std::lround((Start+motion.travel+motion.dwell)*Hz);
        return tank.Next(motion.Rim(t),free);
    }
    bool Pour() {
        if (release || tank.tick!=end || returning) return false;
        ParticleSettings settings;
        settings.lower={0,0,0};
        settings.upper={Side,Side,.64};
        settings.spacing=.01;
        if (!tank.body.ToParticles(tank.grid,drops,settings)) return false;
        amount=drops.Volume();
        returning=true;
        return true;
    }
    double InCup() const {
        if (!returning) return tank.body.Read().inside;
        if (drops.Particles().empty()) return 0;
        const Carry::Cup body({Side*.5+.05,Side*.5,High},angle);
        int n=0;
        for (const auto& a:drops.Particles()) if (body.Contains(a.position)) ++n;
        return n*drops.Volume()/drops.Particles().size();
    }
    bool PourStep() {
        if (!returning || pourTicks>=3*Hz) return false;
        const double targetTime=double(tank.tick+1)/Hz;
        while (targetTime-drops.Time()>1.e-12) {
            double dt=targetTime-drops.Time();
            for (;;) {
                const double tilt=std::min(120.,angle+90.*dt);
                const Carry::Cup body({Side*.5+.05,Side*.5,High},tilt);
                if (drops.Step(dt,&body)) { angle=tilt;break; }
                dt*=.5;
                if (dt<1.e-6) return false;
            }
            if (!tank.grid.Advance(drops.Time())) return false;
            std::vector<std::size_t> hits;
            for (std::size_t i=0;i<drops.Particles().size();++i) {
                const auto p=drops.Particles()[i].position;
                std::size_t cell;
                double surface;
                if (!transfer.Column(tank.grid,p,cell,surface)) return false;
                if (p.z<=surface+drops.ContactRadius()) hits.push_back(i);
            }
            if (!hits.empty()) {
                ExchangeReceipt batch;
                if (!transfer.Land(tank.grid,drops,hits,batch)) return false;
                landed+=batch.volume;
            }
        }
        ++tank.tick;
        ++pourTicks;
        const double error=std::abs(tank.grid.Volume()+drops.Volume()-tank.initial);
        tank.maxError=std::max(tank.maxError,error);
        return tank.maxError<1.e-12;
    }
};
}
