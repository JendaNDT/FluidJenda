#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "FluidJenda/Particles.h"
#include "FluidJendaMaterial.generated.h"

UENUM(BlueprintType)
enum class EFluidJendaPreset : uint8
{
    Water, Oil, Honey, Custom
};

/** Physical properties for one domain. Resolve once when constructing the solver. */
UCLASS(BlueprintType)
class FLUIDJENDARUNTIME_API UFluidJendaMaterial : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FluidJenda")
    EFluidJendaPreset Preset = EFluidJendaPreset::Water;

    /** Use one stable ID per distinct custom liquid in the project. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FluidJenda",
              meta=(EditCondition="Preset == EFluidJendaPreset::Custom", EditConditionHides, ClampMin="4"))
    int32 CustomId = 4;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FluidJenda",
              meta=(EditCondition="Preset == EFluidJendaPreset::Custom", EditConditionHides))
    double CustomDensityKgM3 = 1000.;

    /** Enable Newtonian viscosity instead of XSPH when configuring a particle domain. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FluidJenda")
    bool bPhysicalViscosity = false;

    /** Dynamic viscosity at the chosen temperature in Pa s. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FluidJenda",
              meta=(EditCondition="Preset == EFluidJendaPreset::Custom", EditConditionHides, ClampMin="0"))
    double CustomViscosityPaS = .001;

    bool TryResolve(FluidJenda::FluidMaterial& Out) const;

    bool ConfigureParticles(FluidJenda::ParticleSettings& Settings) const;

    /** SimulatesViscosity describes this particle configuration only, not the shallow grid. */
    UFUNCTION(BlueprintPure, Category="FluidJenda")
    bool GetFluidProperties(int32& MaterialId, double& DensityKgM3,
                            double& ReferenceViscosityPaS, bool& SimulatesViscosity) const;
};
