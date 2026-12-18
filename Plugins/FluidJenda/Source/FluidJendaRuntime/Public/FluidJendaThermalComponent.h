#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FluidJenda/Thermal.h"
#include "FluidJendaThermalComponent.generated.h"

class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FFluidJendaHeatSignal, FName, Kind, int64, EventId,
    double, SimulationSeconds, double, MassGrams, double, EnergyJ);

/** Standalone atmospheric chamber. No mechanical ice load rating. */
UCLASS(ClassGroup=(FluidJenda), meta=(BlueprintSpawnableComponent))
class FLUIDJENDARUNTIME_API UFluidJendaThermalComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda")
    TObjectPtr<UMaterialInstanceDynamic> Surface;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FluidJenda", meta=(ClampMin="0", ClampMax="1"))
    double MistFraction = 0.;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double MistGrams = 0.;

    UPROPERTY(BlueprintAssignable, Category="FluidJenda")
    FFluidJendaHeatSignal OnPhaseChange;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double TemperatureC = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double IceGrams = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double VaporGrams = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double FilmGrams = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double OpenFraction = 0;

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool ResetChamber(double WaterGrams, double Celsius, double FrozenFraction);

    /** One 50 ms simulation step. AmbientW is signed. Lid temperature is 10 C. */
    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool StepChamber(double HeaterW, double AmbientW, bool bEvaporate, bool bColdLid, bool bVent);

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    TArray<uint8> SaveChamber() const;

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    bool LoadChamber(const TArray<uint8>& Data);

    const FluidJenda::ThermalChamber& ReadChamber() const { return Chamber; }
private:
    FluidJenda::ThermalChamber Chamber;
    bool bPublishing = false;
    void RefreshSurface();
};
