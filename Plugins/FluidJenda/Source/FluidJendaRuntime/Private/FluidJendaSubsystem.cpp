#include "FluidJendaSubsystem.h"
#include "FluidJenda/Observations.h"
#include "FluidJenda/Units.h"

void UFluidJendaSubsystem::Attach(const TSharedPtr<FFluidJendaSource>& Source, FVector InOriginCm)
{
    check(IsInGameThread());
    Active = Source;
    OriginCm = InOriginCm;
}

void UFluidJendaSubsystem::Deinitialize()
{
    Active.Reset();
    Super::Deinitialize();
}

double UFluidJendaSubsystem::GetSimulationSeconds() const
{
    const auto Source = Active.Pin();
    return Source ? Source->Field().time : -1.;
}

FFluidJendaReading UFluidJendaSubsystem::SampleWater(FVector PositionCm, int32 Layer,
                                                    double QuerySeconds, double MaxAgeSeconds) const
{
    using namespace FluidJenda;
    using namespace FluidJenda::Units;
    FFluidJendaReading Result;
    const auto Source = Active.Pin();
    if (!Source || Layer<0 || PositionCm.ContainsNaN() || OriginCm.ContainsNaN()) return Result;
    const FVector Local = PositionCm-OriginCm;
    const auto& Grid = Source->Field();
    const auto Sample = SampleFlow(Grid, {CentimetersToMeters(Local.X),
        CentimetersToMeters(Local.Y), static_cast<uint32>(Layer), QuerySeconds, MaxAgeSeconds});
    switch (Sample.Status) {
        case WaterStatus::Wet: Result.Status = EFluidJendaStatus::Wet; break;
        case WaterStatus::Dry: Result.Status = EFluidJendaStatus::Dry; break;
        case WaterStatus::Stale: Result.Status = EFluidJendaStatus::Stale; break;
        case WaterStatus::Outside: Result.Status = EFluidJendaStatus::Outside; break;
        case WaterStatus::Invalid: return Result;
    }
    Result.SimulationSeconds = Sample.TimeSeconds;
    Result.WaterStep = static_cast<int64>(Sample.Step);
    if (Sample.Reading) {
        const auto& Data = *Sample.Reading;
        const auto Fluid = Grid.Material();
        Result.MaterialId = Fluid.Id();
        Result.DensityKgM3 = Fluid.DensityKgM3();
        Result.BottomPressurePa = Fluid.HydrostaticPressurePa(Data.Depth);
        Result.DepthCm = MetersToCentimeters(Data.Depth);
        if (Data.Surface) Result.SurfaceZCm = OriginCm.Z + MetersToCentimeters(*Data.Surface);
        Result.VelocityCmPerSecond = FVector(MetersToCentimeters(Data.VelocityX),
            MetersToCentimeters(Data.VelocityY), 0.);
    }
    return Result;
}
