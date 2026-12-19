#pragma once
#include "FluidJenda/Volume3D.h"

namespace VolumeLab {

// D02 geometry and analytical initial condition. No projection or transport.
struct Tank final : FluidJenda::VolumeSeed {
    FluidJenda::VolumeConfig config;
    explicit Tank(int resolution)
    {
        config.id=1;
        config.nx=config.ny=config.nz=resolution;
        config.dx=1./resolution;
        config.depthM=.5;
    }
    double Reference(double z) const
    {
        return z<config.depthM ? config.material.HydrostaticPressurePa(config.depthM-z,config.gravity) : 0.;
    }
    FluidJenda::VolumeCell Cell(int,int,int k,FluidJenda::VolumeCell box) const override
    {
        box.pressurePa=Reference((k+.5)*config.dx);
        return box;
    }
    FluidJenda::StepResult Prepare(FluidJenda::DomainWorld& world) const
    {
        return world.Prepare({{config,this}});
    }
};

}
