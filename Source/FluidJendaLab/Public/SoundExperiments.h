#pragma once
#include "FluidJenda/WaterSound.h"
#include "FluidJenda/Region.h"
#include "FluidJenda/Thermal.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace SoundLab {
using namespace FluidJenda;
enum Scene { Rain, Walk, Stream, Weir, Pitcher, Dive, Kettle, Count };
inline constexpr const char* names[]={"rain","walk","stream","weir","pitcher","dive","kettle"};
struct Rig {
    Region area;
    ThermalChamber chamber;
    int mode,hz,step=0;
    bool ready=true;
    void require(bool ok,const char*) { ready=ready && ok; }
    double previous=0;
    std::uint32_t seed=6401;
    unsigned random()
    {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return seed;
    }
    explicit Rig(int scene,int rate=120,int cells=20):mode(scene),hz(rate)
    {
        if (rate<2 || rate>240 || cells<2 || cells>100 || mode<0 || mode>=Count) {
            ready=false;
            return;
        }
        area.id=42;
        area.map=6401;
        area.grid=std::make_unique<Flow>(cells,cells,1./cells);
        for (auto& c:area.grid->cells) c.water.h=.3;
        if (mode==Rain || mode==Dive) {
            area.waves.emplace();
            require(area.waves->Reset({1,1,.3,16,16}),"waves");
            if (mode==Dive) require(area.waves->AddMode(1,0,.009,0),"wave");
            else {
                ParticleSettings cfg;
                cfg.spacing=.008;
                cfg.lower={0,0,.26};cfg.upper={1,1,.34};
                area.drops.emplace();
                require(area.drops->Prepare(cfg),"rain");
            }
        }
        HeatSetup s;s.waterK=WaterHeat::BoilK;
        require(chamber.Reset(s)==HeatStatus::Ok,"heat");
    }
    SoundFrame next()
    {
        if (!ready || step>=8*hz) return {};
        const int n=step++;
        const double t=double(n)/hz;
        SoundFrame f;
        f.world=6401;f.tick=step;f.dt=1./hz;f.time=double(step)/hz;
        auto& grid=*area.grid;
        SoundInput a;
        a.id=1;a.region=area.id;a.position={.36,.62,.3};
        Point3 listener{.50,.35,.64};
        if (mode==Rain) {
            const int count=n==hz/2?1:(n>=2*hz && n<5*hz?(n+1)*1000/hz-n*1000/hz:0);
            const unsigned start=random()%16,stride=(random()%8)*2+1;
            const int group=2+int(random()%3);
            for (int j=0;j<count;++j) {
                const unsigned tile=(start+stride*(j/group))%16;
                const double x=.04+.25*(tile%4)+.045*(j%group)+.0001*(random()%100);
                const double y=.04+.25*(tile/4)+.0001*(random()%1600);
                const double z=grid.cells[0].water.h+.003;
                const double speed=count==1?.35:.25+.0001*(random()%950);
                require(area.QueueDrop({{x,y,z},{0,0,-speed}},area.tick),"queue");
            }
            require(area.StepDrops(f.dt),"land");
            CollectImpacts(area,f);
            require(f.inputs.size()==unsigned(count),"contact count");
        } else if (mode==Dive) {
            require(area.waves->Advance(f.dt),"advance");
            grid.time=area.waves->Time();
            f.time=grid.time;
            listener.x=.1;
            listener.z=t<2?.44-.13*t:t<3?.18:t<4?.18+.12*(t-3):t<5?.3:
                t<6?.3+.14*(t-5):.44;
            if (t>=.2 && t<6.7) {
                a.kind=SoundKind::Fall;a.flowM3s=.052;a.fallM=1.5;a.airFraction=.55;
                f.inputs.push_back(a);
            }
        } else {
            grid.time=f.time;
            if (mode==Walk) {
                // Prescribed gait. A stationary foot is not a new strike.
                const bool wet=t>=1 && t<6;
                auto& c=grid.cells[std::size_t(.62/grid.dx)*grid.nx+std::size_t(.36/grid.dx)];
                c.water.h=wet?.045:0;
                c.water.qy=t>=3 && t<5?.018:0;
                if (n%(hz/2)==0 && (t<3 || t>=5)) {
                    const auto r=ProbeWater(area.View(),{.36,.62,0,f.time,0});
                    a.kind=SoundKind::Foot;a.id=n+1;a.depthM=r.depth;
                    a.position.x+=n%hz?.13:-.13;
                    a.speedMps=std::abs(1.45-r.current.y);
                    f.inputs.push_back(a);
                }
            } else if (mode==Stream) {
                const bool open=(t>=.5 && t<3) || (t>=4 && t<6.7);
                const double speed=open?.64+.15*std::sin(12*t)+.06*std::cos(21*t):0;
                for (auto& c:grid.cells) c.water={.12,.12*speed,0};
                require(BrookAt(area.View(),a.position,.48,.12,previous,1,f),"brook");
                previous=speed;
            } else if (mode==Weir && t>=.5 && t<6.6) {
                a.kind=SoundKind::Fall;a.flowM3s=.036;a.fallM=t<3.5?.6:3.;
                a.airFraction=t<3.5?.28:.65;
                f.inputs.push_back(a);
            } else if (mode==Pitcher) {
                const int m=n/(2*hz);
                const double phase=t-2*m;
                if (m<3 && phase>=.15 && phase<1.6) {
                    a.kind=SoundKind::Pour;a.material=1+m;a.id=1+m;
                    a.fallM=.2;a.fill=(phase-.15)/1.45;
                    a.flowM3s=.00028*std::min({1.,(phase-.15)*5,(1.6-phase)*5});
                    f.inputs.push_back(a);
                }
            } else if (mode==Kettle) {
                HeatInput u;
                u.heaterW=t<.45 || t>=6.5?0:t<3?10:48;
                u.mixingM3s=.0015;
                require(chamber.Step(f.dt,u),"boil");
                CollectHeat(chamber,a.region,0,a.position,f);
            }
        }
        f.listener=Listen(area.View(),listener,0,f.time,f.dt,mode==Dive?SurfaceKind::WithWaves:SurfaceKind::Base);
        return ready?std::move(f):SoundFrame{};
    }
};
}
