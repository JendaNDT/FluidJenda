#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FluidJenda/Mixture.h"
#include "FluidJendaMixtureComponent.generated.h"

class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EFluidJendaMixture : uint8
{
    Layers, StirredOil, Solute, Honey
};

/** One local 10 cm tank. Input coordinates are centimetres from its bottom corner. */
UCLASS(ClassGroup=(FluidJenda), meta=(BlueprintSpawnableComponent))
class FLUIDJENDARUNTIME_API UFluidJendaMixtureComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda")
    TObjectPtr<UMaterialInstanceDynamic> CameraMaterial;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int32 LayerId = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    bool bInsideLiquid = false;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    float RefractiveIndex = 1.f;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    FLinearColor Transmission = FLinearColor::White;

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool ResetTank(EFluidJendaMixture Experiment);

    /** Exactly one step of 0.01 s. Drive from fixed simulation time. */
    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool StepTank();

    /** Optical path in a single sampled medium. Also resets the material in air. */
    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool SampleCamera(FVector LocalCm, float PathCm);

    bool Present(const FluidJenda::Mixture& Tank, FVector LocalCm, float PathCm);
private:
    FluidJenda::Mixture LocalTank;
};
