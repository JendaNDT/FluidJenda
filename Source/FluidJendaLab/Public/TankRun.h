#pragma once
#include "FluidJenda/Volume3D.h"

namespace Lab {
// Fixed laboratory geometry. All lengths are in metres, all times in seconds.
template<int Scale>
struct TankModel final : FluidJenda::VolumeSeed {
    static_assert(Scale>0);
    static constexpr int X=40*Scale,Y=12*Scale,Z=20*Scale;
    static constexpr int Gate=14*Scale,Sill=8*Scale,Lift=4*Scale;
    static constexpr double H=.075/Scale,Dt=.01;
    static constexpr double MaxStep=Scale==1 ? 0. : Dt/Scale;
    static constexpr int Preview=31;
    FluidJenda::DomainWorld world;
    int frame=0;
    static bool Solid(int i,int j,int k) {
        const bool shelf=i<Gate && k<Sill;
        const bool block=i>=27*Scale && i<30*Scale && j>=6*Scale && j<10*Scale && k<6*Scale;
        return shelf || block;
    }
    FluidJenda::VolumeCell Cell(int i,int j,int k,FluidJenda::VolumeCell c) const override {
        c.beta=Solid(i,j,k) ? 0 : 1;
        const int level=(i<Gate ? 17 : 2)*Scale;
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
    FluidJenda::StepResult Step(double maxStep=MaxStep) {
        using namespace FluidJenda;
        VolumeInputs in;
        in.mode=VolumeMode::FreeSurface;
        in.settleTraces=true;
        in.maxSubstep=maxStep;
        in.revision=world.AcquireSnapshot()->revision;
        in.gates={{69,Gate,Sill+Lift}};
        if (!frame) in.markers={{Dt,1,69}};
        VolumeTrial trial;
        auto result=world.TryAdvance((frame+1)*Dt,in,trial);
        for(int attempt=0;attempt<6 && result.status==StepStatus::RetrySmallerDt;++attempt) {
            if(!(result.recommendedDt>0)) break;
            const double reduced=result.recommendedDt*.85;
            if(!in.maxSubstep || reduced<in.maxSubstep) in.maxSubstep=reduced;
            result=world.TryAdvance((frame+1)*Dt,in,trial);
        }
        if (!result) return result;
        result=world.Commit(trial);
        if (result) ++frame;
        return result;
    }
};
using TankRun=TankModel<1>;
using FilmRun=TankModel<2>;
}
