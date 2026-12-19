#include "TankCheckpoint.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

using Run=Lab::TankRun;
using Save=Lab::TankCheckpoint;
int main(int argc,char** argv) {
    Run tank,restored;
    if(!tank.Start()) return 1;
    auto old=tank.world.AcquireSnapshot();
    const double v=old->Find(69)->VolumeM3();
    int stop=argc>1 ? std::atoi(argv[1]) : 100;
    const int fps=argc>2 ? std::atoi(argv[2]) : 60;
    const int resume=argc>3 ? std::atoi(argv[3]) : -1;
    int videoFrame=0;
    for(int n=0;n<stop;++n) {
        while(videoFrame*100<(n+1)*fps) ++videoFrame;
        if(n==resume && !Save::Load(tank,Save::Save(tank))) return 11;
        const bool checkpoint=n==0 || n==19 || n==31;
        if(checkpoint) {
            auto words=Save::Save(tank);
            if(!Save::Load(restored,words) || Save::Save(restored)!=words) return 4;
            auto held=restored.world.AcquireSnapshot();
            words[228]^=1;
            if(Save::Load(restored,words) || restored.world.AcquireSnapshot()!=held) return 5;
            words.pop_back();
            if(Save::Load(restored,words) || restored.world.AcquireSnapshot()!=held) return 6;
        }
        auto r=tank.Step();
        if(!r) {
            std::cerr<<n<<" "<<r.reason<<" "<<r.recommendedDt<<"\n";
            return 2;
        }
        auto state=tank.world.AcquireSnapshot();
        const auto* grid=state->Find(69);
        if(std::abs(grid->VolumeM3()-v)>1.e-9) return 3;
        if(state->events.size()!=(n==0?1u:0u) || (!n && state->events[0].id!=1)) return 12;
        if(n<100) {
            if(!restored.Step() || Save::Save(restored)!=Save::Save(tank)) return 7;
            for(auto& s:{state,restored.world.AcquireSnapshot()})
                if(s->events.size()!=(n==0?1u:0u) || (!n && s->events[0].id!=1)) return 8;
        }
        if(n==30) {
            FluidJenda::VolumeProbe air,jet;
            if(!state->Probe({-.2625,-.0375,.2625},air) || !state->Probe({-.2625,-.0375,.6375},jet)
               || air.cell.alpha>.01 || jet.cell.alpha<.5 || jet.velocity.z>=0) return 9;
        }
        if(n%100==99 || n+1==stop) {
            double fast=0;
            int x=0,y=0,z=0;
            for(int i=0;i<Run::X;++i) for(int j=0;j<Run::Y;++j) for(int k=1;k<Run::Z;++k) {
                double w=grid->Face(FluidJenda::MacAxis::Z,i,j,k)->speed;
                if(std::abs(w)>std::abs(fast)) {fast=w;x=i;y=j;z=k;}
            }
            std::cout<<Save::Save(tank).back()<<" "<<state->time<<" s "<<grid->Projection().steps<<" steps, w="<<fast<<" at "
                <<x<<","<<y<<","<<z<<" alpha "<<grid->Cell(x,y,z-1)->alpha<<","<<grid->Cell(x,y,z)->alpha<<std::endl;
        }
    }
    if(videoFrame!=(stop*fps+99)/100) return 13;
    if(!tank.Start() || old->time || old->revision==tank.world.AcquireSnapshot()->revision) return 10;
    std::cout<<"Tank69 PASS\n";
}
