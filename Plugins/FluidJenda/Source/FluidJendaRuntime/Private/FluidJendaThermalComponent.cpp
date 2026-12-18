#include "FluidJendaThermalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

bool UFluidJendaThermalComponent::ResetChamber(double WaterGrams, double Celsius, double FrozenFraction)
{
    if (!IsInGameThread() || bPublishing) return false;
    FluidJenda::HeatSetup Setup;
    Setup.waterKg = WaterGrams / 1000.;
    Setup.waterK = Celsius + FluidJenda::WaterHeat::MeltK;
    Setup.iceFraction = FrozenFraction;
    if (Chamber.Reset(Setup) != FluidJenda::HeatStatus::Ok) return false;
    RefreshSurface();
    return true;
}

bool UFluidJendaThermalComponent::StepChamber(double HeaterW, double AmbientW, bool bEvaporate,
                                             bool bColdLid, bool bVent)
{
    if (!IsInGameThread() || bPublishing) return false;
    FluidJenda::HeatInput Input;
    Input.mistFraction = MistFraction;
    Input.heaterW = HeaterW;
    Input.ambientW = AmbientW;
    Input.evaporationM3s = bEvaporate ? .001 : 0.;
    Input.mixingM3s = .0015;
    Input.condensationM3s = bColdLid ? .002 : 0.;
    Input.ventM3s = bVent ? .001 : 0.;
    if (!Chamber.Step(.05, Input)) return false;
    TGuardValue<bool> Guard(bPublishing, true);
    RefreshSurface();
    static const FName Labels[] = {TEXT("Freeze"), TEXT("Melt"), TEXT("Evaporate"), TEXT("Boil"),
        TEXT("Condense"), TEXT("Drip"), TEXT("Exhaust")};
    for (const auto& Event : Chamber.Events())
        OnPhaseChange.Broadcast(Labels[int32(Event.kind)], int64(Event.id), Event.seconds,
                                Event.kg*1000., Event.joules);
    return true;
}

TArray<uint8> UFluidJendaThermalComponent::SaveChamber() const
{
    TArray<uint8> Result;
    if (!IsInGameThread()) return Result;
    const auto Bytes = Chamber.Save();
    if (!Bytes.empty()) Result.Append(Bytes.data(), int32(Bytes.size()));
    return Result;
}

bool UFluidJendaThermalComponent::LoadChamber(const TArray<uint8>& Data)
{
    if (!IsInGameThread() || bPublishing || Data.Num() != int32(FluidJenda::ThermalChamber::StateBytes)) return false;
    const FluidJenda::ThermalChamber::Bytes Bytes(Data.GetData(), Data.GetData()+Data.Num());
    if (!Chamber.Restore(Bytes, 6301)) return false;
    RefreshSurface();
    return true;
}

void UFluidJendaThermalComponent::RefreshSurface()
{
    const auto State = Chamber.Sample();
    TemperatureC = State.waterK - FluidJenda::WaterHeat::MeltK;
    IceGrams = State.iceKg*1000.;
    VaporGrams = State.vaporKg*1000.;
    MistGrams = State.mistKg*1000.;
    FilmGrams = State.filmKg*1000.;
    OpenFraction = State.surface.flowFactor;
    if (!IsValid(Surface.Get())) return;
    Surface->SetScalarParameterValue(TEXT("FJTemperatureC"), float(TemperatureC));
    Surface->SetScalarParameterValue(TEXT("FJOpenFraction"), float(OpenFraction));
    Surface->SetScalarParameterValue(TEXT("FJIceCm"), float(State.surface.iceDepthM*100.));
    Surface->SetScalarParameterValue(TEXT("FJLevelCm"), float(State.surface.levelM*100.));
    Surface->SetScalarParameterValue(TEXT("FJMistExtinctionPerM"), float(State.mistExtinctionPerM));
    Surface->SetScalarParameterValue(TEXT("FJCondensateG"), float(FilmGrams));
    Surface->SetScalarParameterValue(TEXT("FJViscosityPaS"), float(State.liquid.viscosity));
}
