#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FluidJenda/WaterView.h"
#include "FluidJendaSubsystem.generated.h"

UENUM(BlueprintType)
enum class EFluidJendaStatus : uint8
{
    Invalid, Outside, Stale, Dry, Wet
};

USTRUCT(BlueprintType)
struct FLUIDJENDARUNTIME_API FFluidJendaReading
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    EFluidJendaStatus Status = EFluidJendaStatus::Invalid;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DepthCm = 0;
    // Defined only when Status == Wet.
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double SurfaceZCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    FVector VelocityCmPerSecond = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double SimulationSeconds = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int64 WaterStep = 0;
    // Material values are available for Wet and Dry samples.
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int32 MaterialId = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DensityKgM3 = 0;
    /** Hydrostatic gauge pressure at the bed. Excludes wave impact and atmospheric pressure. */
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double BottomPressurePa = 0;
};

UENUM(BlueprintType)
enum class EFluidJendaSurface : uint8
{
    Base, WithWaves
};

USTRUCT(BlueprintType)
struct FLUIDJENDARUNTIME_API FFluidJendaDetailedReading
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    EFluidJendaStatus Status = EFluidJendaStatus::Invalid;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int64 RegionId = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int64 LayerId = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int64 Revision = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    bool bHasColumn = false;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    bool bHasSurface = false;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    bool bHasWaves = false;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    bool bHasCurrent = false;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double SimulationSeconds = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double AgeSeconds = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double BedZCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double BaseZCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DisplacementCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double SurfaceZCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DepthCm = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double WaveSpeedZCmPerSecond = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    FVector Normal = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    FVector CurrentCmPerSecond = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int32 MaterialId = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DensityKgM3 = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double DynamicViscosityPaS = 0;
    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    double BottomPressurePa = 0;
};

// Game thread only. The host owns the solver. Each world observes its own source.
struct FLUIDJENDARUNTIME_API FFluidJendaSource
{
    virtual ~FFluidJendaSource() = default;
    virtual const FluidJenda::Flow& Field() const = 0;
    // Override for a committed wave field or a separate observation tank.
    virtual FluidJenda::WaterView View() const
    {
        const auto& Grid = Field();
        return {&Grid, nullptr, nullptr, 0, 0, Grid.steps, {}};
    }
};

UCLASS()
class FLUIDJENDARUNTIME_API UFluidJendaSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Attach(const TSharedPtr<FFluidJendaSource>& Source, FVector InOriginCm);
    virtual void Deinitialize() override;

    /** Use simulation time, in seconds. Only Wet and Dry are valid samples. */
    UFUNCTION(BlueprintPure, Category="FluidJenda")
    FFluidJendaReading SampleWater(FVector PositionCm, int32 Layer, double QuerySeconds, double MaxAgeSeconds) const;

    /** WithWaves requires a compatible wave source. Check Status and availability first. */
    UFUNCTION(BlueprintPure, Category="FluidJenda")
    FFluidJendaDetailedReading SampleWaterDetailed(FVector PositionCm, int32 Layer, double QuerySeconds,
                                                   double MaxAgeSeconds, EFluidJendaSurface Surface) const;

    UFUNCTION(BlueprintPure, Category="FluidJenda")
    TArray<FFluidJendaDetailedReading> SampleWaterBatch(const TArray<FVector>& PositionsCm, int32 Layer,
        double QuerySeconds, double MaxAgeSeconds, EFluidJendaSurface Surface) const;

    UFUNCTION(BlueprintPure, Category="FluidJenda")
    double GetSimulationSeconds() const;
private:
    TWeakPtr<FFluidJendaSource> Active;
    FVector OriginCm = FVector::ZeroVector;
};
