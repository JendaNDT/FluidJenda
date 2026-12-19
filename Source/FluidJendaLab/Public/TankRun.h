#pragma once
#include "FluidJenda/Volume3D.h"

namespace Lab {
// Fixed laboratory geometry. All lengths are in metres, all times in seconds.
struct TankRun final : FluidJenda::VolumeSeed {
    static constexpr int X=40,Y=12,Z=20,Gate=14,Sill=8,Lift=4;
    static constexpr double H=.075,Dt=.01;
    static constexpr int Preview=31;
    FluidJenda::DomainWorld world;
    int frame=0;
    FluidJenda::VolumeCell Cell(int i,int j,int k,FluidJenda::VolumeCell c) const override {
        const bool shelf=i<Gate && k<Sill;
        const bool block=i>=27 && i<30 && j>=6 && j<10 && k<6;
        c.beta=shelf || block ? 0 : 1;
        const int level=i<Gate ? 17 : 2;
        c.alpha=c.beta && k<level ? 1 : 0;
        c.pressurePa=c.alpha*9810.*H*(level-k-.5);
        return c;
    }
    FluidJenda::VolumeFace Face(FluidJenda::MacAxis a,int i,int,int,FluidJenda::VolumeFace f) const override {
        if (a==FluidJenda::MacAxis::X && i==Gate) f.areaM2=0;
        return f;
    }
    FluidJenda::StepResult Start(const FluidJenda::VolumeSeed* saved=nullptr,int atFrame=0) {
        FluidJenda::VolumeConfig c;
        c.id=69; c.nx=X; c.ny=Y; c.nz=Z; c.dx=H;
        c.origin={-X*H*.5,-Y*H*.5,0};
        auto result=world.Prepare({{c,saved ? saved : this}},atFrame*Dt);
        if(result) frame=atFrame;
        return result;
    }
    FluidJenda::StepResult Step() {
        using namespace FluidJenda;
        VolumeInputs in;
        in.mode=VolumeMode::FreeSurface;
        in.settleTraces=true;
        in.revision=world.AcquireSnapshot()->revision;
        in.gates={{69,Gate,Sill+Lift}};
        if (!frame) in.markers={{Dt,1,69}};
        VolumeTrial trial;
        auto result=world.TryAdvance((frame+1)*Dt,in,trial);
        for(int attempt=0;attempt<6 && result.status==StepStatus::RetrySmallerDt;++attempt) {
            if(!(result.recommendedDt>0)) break;
            in.maxSubstep=result.recommendedDt*.85;
            result=world.TryAdvance((frame+1)*Dt,in,trial);
        }
        if (!result) return result;
        result=world.Commit(trial);
        if (result) ++frame;
        return result;
    }
};
}
