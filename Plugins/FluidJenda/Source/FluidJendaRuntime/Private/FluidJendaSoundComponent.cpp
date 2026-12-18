#include "FluidJendaSoundComponent.h"
#include "FluidJenda/Region.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWaveProcedural.h"

bool UFluidJendaSoundComponent::ObserveRegion(const FluidJenda::Region& Area, double StepSeconds,
    int32 Layer, const std::vector<FluidJenda::SoundInput>& Extra, bool bRestored)
{
    if (!IsInGameThread() || !GetWorld() || !Area.grid || Layer < 0) return false;
    APlayerController* Controller = GetWorld()->GetFirstPlayerController();
    if (!Controller || !Controller->IsLocalController()) return false;
    FVector Ear, Forward, Right;
    Controller->GetAudioListenerPosition(Ear, Forward, Right);
    FluidJenda::SoundFrame Frame;
    Frame.world = (uint64(Area.map) << 32) | Area.id;
    Frame.time = Area.grid->time;
    Frame.tick = Area.tick;
    Frame.dt = StepSeconds;
    const auto Mode = Area.waves && Area.waves->Ready() ?
        FluidJenda::SurfaceKind::WithWaves : FluidJenda::SurfaceKind::Base;
    Frame.listener = FluidJenda::Listen(Area.View(), {Ear.X*.01, Ear.Y*.01, Ear.Z*.01},
        uint32(Layer), Frame.time, StepSeconds, Mode);
    Frame.listener.right = {Right.X, Right.Y, Right.Z};
    Frame.inputs = Extra;
    FluidJenda::CollectImpacts(Area, Frame);
    return Submit(Frame, bRestored);
}

bool UFluidJendaSoundComponent::Submit(const FluidJenda::SoundFrame& Snapshot, bool bRestored)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_WaterSound);
    if (!IsInGameThread() || !GetWorld() || bPaused) return false;
    if (!MetaSoundSources.IsEmpty())
    {
        if (MetaSoundSources.Num()!=6) return false;
        for (auto Source : MetaSoundSources) if (!IsValid(Source.Get())) return false;
    }
    const bool bReset = bRestored || Snapshot.world != CurrentWorld;
    if (!Mixer.Submit(Snapshot, bRestored)) return false;
    if (bReset)
    {
        if (Player) Player->Stop();
        if (Wave) Wave->ResetAudio();
        for (auto& Pair : Slots) if (Pair.Value) Pair.Value->DestroyComponent();
        Slots.Reset();
    }
    CurrentWorld = Snapshot.world;
    ActiveVoices = int32(Mixer.Voices().size());
    UnderwaterMix = float(Mixer.Report().underwater);
    return MetaSoundSources.IsEmpty() ? SendAudio() : SendControls();
}

bool UFluidJendaSoundComponent::SendAudio()
{
    std::vector<std::int16_t> Block;
    if (!Mixer.Render(Block)) return false;
    if (ActiveVoices > 0) QuietFrames = 0;
    else
    {
        if (!Player || !Player->IsPlaying()) return true;
        QuietFrames += int32(Block.size()/2);
        if (QuietFrames >= int32(FluidJenda::WaterSound::Rate/3))
        {
            Player->Stop();
            Wave->ResetAudio();
            return true;
        }
    }
    if (!Wave)
    {
        Wave = NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(FluidJenda::WaterSound::Rate);
        Wave->NumChannels = 2;
        Wave->Duration = INDEFINITELY_LOOPING_DURATION;
        Wave->bLooping = false;
    }
    if (!Player)
    {
        Player = UGameplayStatics::CreateSound2D(this, Wave.Get(), 1.f, 1.f, 0.f, nullptr, false, false);
        if (!Player) return false;
    }
    // Never queue an unbounded backlog when accelerated simulation outruns the device.
    if (Wave->GetAvailableAudioByteCount() > int32(FluidJenda::WaterSound::Rate))
    {
        Wave->ResetAudio();
        ++QueueResets;
    }
    if (ActiveVoices > 0 || Player->IsPlaying())
    {
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Block.data()), int32(Block.size()*sizeof(int16)));
        if (!Player->IsPlaying()) Player->Play();
    }

    return true;
}

bool UFluidJendaSoundComponent::SendControls()
{
    TSet<int64> Keep;
    for (const auto& Voice : Mixer.Voices()) Keep.Add(int64(Voice.serial));
    for (auto It=Slots.CreateIterator(); It; ++It)
    {
        if (Keep.Contains(It.Key())) continue;
        if (It.Value()) It.Value()->DestroyComponent();
        It.RemoveCurrent();
    }
    for (const auto& Voice : Mixer.Voices())
    {
        auto& Audio = Slots.FindOrAdd(int64(Voice.serial));
        const auto& Input = Voice.source;
        const bool bNew = !Audio;
        if (bNew)
        {
            Audio = UGameplayStatics::CreateSound2D(this, MetaSoundSources[int32(Input.kind)].Get(),
                1.f, 1.f, 0.f, nullptr, false, false);
            if (!Audio) return false;
        }
        Audio->SetFloatParameter(TEXT("FJGain"), float(Voice.gain));
        Audio->SetFloatParameter(TEXT("FJPitch"), float(Voice.pitch));
        Audio->SetFloatParameter(TEXT("FJPan"), float(Voice.pan));
        Audio->SetFloatParameter(TEXT("FJCutoffHz"), float(Voice.cutoffHz));
        Audio->SetFloatParameter(TEXT("FJWet"), UnderwaterMix);
        Audio->SetFloatParameter(TEXT("FJFlow"), float(Input.flowM3s));
        Audio->SetFloatParameter(TEXT("FJImpulse"), float(Input.impulseNs));
        Audio->SetFloatParameter(TEXT("FJAir"), float(Input.airFraction));
        Audio->SetFloatParameter(TEXT("FJFill"), float(Input.fill));
        Audio->SetFloatParameter(TEXT("FJPower"), float(Input.watts));
        Audio->SetIntParameter(TEXT("FJMaterial"), Input.material);
        if (bNew) Audio->Play();
    }
    return true;
}

void UFluidJendaSoundComponent::PauseWaterSound(bool bPause)
{
    if (!IsInGameThread()) return;
    bPaused = bPause;
    if (Player) Player->SetPaused(bPause);
    for (auto& Pair : Slots) if (Pair.Value) Pair.Value->SetPaused(bPause);
}

void UFluidJendaSoundComponent::StopWaterSound()
{
    if (!IsInGameThread()) return;
    if (Player) Player->DestroyComponent();
    if (Wave) Wave->ResetAudio();
    for (auto& Pair : Slots) if (Pair.Value) Pair.Value->DestroyComponent();
    Slots.Reset();
    Player = nullptr;
    Wave = nullptr;
    Mixer.Clear();
    ActiveVoices = 0;
    UnderwaterMix = 0.f;
    QuietFrames = 0;
    CurrentWorld = 0;
    bPaused = false;
}

void UFluidJendaSoundComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    StopWaterSound();
    Super::EndPlay(Reason);
}
