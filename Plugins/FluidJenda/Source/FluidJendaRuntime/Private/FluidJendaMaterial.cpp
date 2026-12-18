#include "FluidJendaMaterial.h"

bool UFluidJendaMaterial::TryResolve(FluidJenda::FluidMaterial& Out) const
{
    using FluidJenda::FluidMaterial;
    switch (Preset) {
        case EFluidJendaPreset::Water: Out = FluidMaterial::Water(); return true;
        case EFluidJendaPreset::Oil: Out = FluidMaterial::Oil(); return true;
        case EFluidJendaPreset::Honey: Out = FluidMaterial::Honey(); return true;
        case EFluidJendaPreset::Custom:
            return FluidMaterial::TryCustom(CustomId, CustomDensityKgM3, CustomViscosityPaS, Out);
        default: return false;
    }
}

bool UFluidJendaMaterial::ConfigureParticles(FluidJenda::ParticleSettings& Settings) const
{
    const FluidJenda::Capillarity Surface{SurfaceTensionNm, bWetFloor, ContactAngleDeg};
    if (!Surface.Valid() || !TryResolve(Settings.material)) return false;
    Settings.capillarity = Surface;
    Settings.physicalViscosity = bPhysicalViscosity;
    return true;
}

bool UFluidJendaMaterial::GetFluidProperties(int32& MaterialId, double& DensityKgM3,
                                           double& ReferenceViscosityPaS, bool& SimulatesViscosity) const
{
    FluidJenda::FluidMaterial Fluid;
    const bool Valid = TryResolve(Fluid);
    MaterialId = Valid ? Fluid.Id() : 0;
    DensityKgM3 = Valid ? Fluid.DensityKgM3() : 0.;
    ReferenceViscosityPaS = Valid ? Fluid.DynamicViscosityPaS() : 0.;
    SimulatesViscosity = Valid && bPhysicalViscosity && ReferenceViscosityPaS>0.;
    return Valid;
}
