#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FluidJenda/Volume3D.h"
#include "FluidJendaVolumeComponent.generated.h"

// Game thread only. A batch retains one immutable revision, even across a reset.
struct FFluidJendaVolumeBatch
{
    FluidJenda::VolumeSnapshot Snapshot;
    FVector Origin=FVector::ZeroVector;
    double UnitsPerMetre=100;

    bool Read(FVector Position,FluidJenda::VolumeProbe& Out) const {
        if(!Snapshot || !FMath::IsFinite(UnitsPerMetre) || UnitsPerMetre<=0) return false;
        const FVector P=(Position-Origin)/UnitsPerMetre;
        return Snapshot->Probe({P.X,P.Y,P.Z},Out);
    }

    bool ReadMany(TConstArrayView<FVector> Positions,TArray<FluidJenda::VolumeProbe>& Out) const {
        Out.Reset(Positions.Num());
        for(const auto& P:Positions) {
            if(!Read(P,Out.AddDefaulted_GetRef())) { Out.Reset(); return false; }
        }
        return true;
    }
};

UCLASS(ClassGroup=FluidJenda,meta=(BlueprintSpawnableComponent))
class FLUIDJENDARUNTIME_API UFluidJendaVolumeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    void Publish(FluidJenda::VolumeSnapshot State,FVector Origin=FVector::ZeroVector,double UnitsPerMetre=100) {
        Current={MoveTemp(State),Origin,UnitsPerMetre};
    }
    FFluidJendaVolumeBatch Acquire() const { return Current; }
    bool IsCurrent(const FFluidJendaVolumeBatch& Batch) const {
        return Batch.Snapshot && Batch.Snapshot==Current.Snapshot && Batch.Origin==Current.Origin
            && Batch.UnitsPerMetre==Current.UnitsPerMetre;
    }
private:
    FFluidJendaVolumeBatch Current;
};
