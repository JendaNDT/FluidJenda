#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FluidJenda/WaterSound.h"
#include "FluidJendaSoundComponent.generated.h"

class UAudioComponent;
class USoundBase;
class USoundWaveProcedural;

/** One instance per listener. Feed accepted solver frames on the game thread. */
UCLASS(ClassGroup=(FluidJenda), meta=(BlueprintSpawnableComponent))
class FLUIDJENDARUNTIME_API UFluidJendaSoundComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    /** Empty uses the built-in stereo synthesizer. Otherwise supply all six sources
        in order Drop, Foot, Brook, Fall, Pour, Boil. Configure before playback. */
    UPROPERTY(EditAnywhere, Category="FluidJenda")
    TArray<TObjectPtr<USoundBase>> MetaSoundSources;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int32 ActiveVoices = 0;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    float UnderwaterMix = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="FluidJenda")
    int32 QueueResets = 0;

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    void StopWaterSound();

    UFUNCTION(BlueprintCallable, Category="FluidJenda")
    void PauseWaterSound(bool bPause);

    /** Snapshot must already contain a listener query and source positions in metres. */
    bool Submit(const FluidJenda::SoundFrame& Snapshot, bool bRestored = false);

    /** Samples the first local controller's audio listener. All coordinates in SI
        relative to the UE world origin. Extra contains continuous sources or contacts. */
    bool ObserveRegion(const FluidJenda::Region& Area, double StepSeconds, int32 Layer,
                       const std::vector<FluidJenda::SoundInput>& Extra = {}, bool bRestored = false);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> Wave;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Player;

    UPROPERTY(Transient)
    TMap<int64,TObjectPtr<UAudioComponent>> Slots;

    FluidJenda::WaterSound Mixer;
    uint64 CurrentWorld = 0;
    bool bPaused = false;
    int32 QuietFrames = 0;
    bool SendControls();
    bool SendAudio();
};
