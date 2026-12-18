#include "FluidJendaSubsystem.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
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
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_QueryBase);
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

FFluidJendaDetailedReading UFluidJendaSubsystem::SampleWaterDetailed(
    FVector PositionCm, int32 Layer, double QuerySeconds, double MaxAgeSeconds, EFluidJendaSurface Surface) const
{
    return SampleWaterBatch({PositionCm}, Layer, QuerySeconds, MaxAgeSeconds, Surface)[0];
}

TArray<FFluidJendaDetailedReading> UFluidJendaSubsystem::SampleWaterBatch(
    const TArray<FVector>& PositionsCm, int32 Layer, double QuerySeconds, double MaxAgeSeconds,
    EFluidJendaSurface Surface) const
{
    using namespace FluidJenda;
    using namespace FluidJenda::Units;
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_QueryBatch);
    TArray<FFluidJendaDetailedReading> Output;
    Output.SetNum(PositionsCm.Num());
    if (!IsInGameThread() || Layer<0 || OriginCm.ContainsNaN() ||
        (Surface!=EFluidJendaSurface::Base && Surface!=EFluidJendaSurface::WithWaves)) return Output;
    const auto Source = Active.Pin();
    if (!Source) return Output;
    const auto View = Source->View();
    if (View.revision>static_cast<uint64>(MAX_int64)) return Output;
    std::vector<WaterQuery> Queries;
    Queries.reserve(PositionsCm.Num());
    for (const FVector& Position : PositionsCm)
    {
        const FVector Local = Position-OriginCm;
        Queries.push_back({CentimetersToMeters(Local.X), CentimetersToMeters(Local.Y),
            static_cast<uint32>(Layer), Position.ContainsNaN() ? -1. : QuerySeconds, MaxAgeSeconds});
    }
    const auto Samples = ProbeWaterBatch(View, Queries, Surface==EFluidJendaSurface::Base ?
        SurfaceKind::Base : SurfaceKind::WithWaves);
    for (int32 Index=0; Index<Output.Num(); ++Index)
    {
        auto& Result = Output[Index];
        const auto& S = Samples[Index];
        switch (S.status)
        {
            case WaterStatus::Wet: Result.Status=EFluidJendaStatus::Wet; break;
            case WaterStatus::Dry: Result.Status=EFluidJendaStatus::Dry; break;
            case WaterStatus::Stale: Result.Status=EFluidJendaStatus::Stale; break;
            case WaterStatus::Outside: Result.Status=EFluidJendaStatus::Outside; break;
            case WaterStatus::Invalid: break;
        }
        Result.RegionId=S.region;
        Result.LayerId=S.layer;
        Result.Revision=static_cast<int64>(S.revision);
        Result.SimulationSeconds=S.time;
        Result.AgeSeconds=S.age;
        Result.bHasColumn=S.hasColumn;
        Result.bHasSurface=S.hasSurface;
        Result.bHasWaves=S.hasWaves;
        Result.bHasCurrent=S.hasCurrent;
        if (!S.hasColumn) continue;
        Result.BedZCm=OriginCm.Z+MetersToCentimeters(S.bed);
        Result.MaterialId=S.materialId;
        Result.DensityKgM3=S.density;
        Result.DynamicViscosityPaS=S.viscosity;
        Result.BottomPressurePa=S.bottomPressure;
        if (!S.hasSurface) continue;
        Result.BaseZCm=OriginCm.Z+MetersToCentimeters(S.base);
        Result.DisplacementCm=MetersToCentimeters(S.elevation);
        Result.SurfaceZCm=OriginCm.Z+MetersToCentimeters(S.height);
        Result.DepthCm=MetersToCentimeters(S.depth);
        Result.Normal=FVector(S.normal.x,S.normal.y,S.normal.z);
        Result.CurrentCmPerSecond=FVector(MetersToCentimeters(S.current.x),MetersToCentimeters(S.current.y),0.);
        Result.WaveSpeedZCmPerSecond=MetersToCentimeters(S.verticalSpeed);
    }
    return Output;
}
