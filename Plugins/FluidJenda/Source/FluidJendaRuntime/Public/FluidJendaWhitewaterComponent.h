#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FluidJenda/Whitewater.h"
#include "FluidJendaWhitewaterComponent.generated.h"

class UNiagaraComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

/** Optional presentation sink. One instance per region. Never owns physical water. */
UCLASS(ClassGroup=(FluidJenda), meta=(BlueprintSpawnableComponent))
class FLUIDJENDARUNTIME_API UFluidJendaWhitewaterComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda")
    TObjectPtr<UMaterialInstanceDynamic> Surface;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda")
    TObjectPtr<UNiagaraComponent> Effects;

    /** Total live optical samples. Actual liquid particles are not part of this budget. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda", meta=(ClampMin="0", ClampMax="65536"))
    int32 MaxSamples = 1024;

    /** Call on the game thread after each accepted step. */
    void Observe(const FluidJenda::Region& Area);
    /** Call once per displayed frame, with the world offset of the simulation in cm. */
    bool Present(const FluidJenda::Region& Area, FVector WorldOriginCm);

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    void ClearWhitewater();

private:
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Coverage;

    FluidJenda::Whitewater Visuals;
};
