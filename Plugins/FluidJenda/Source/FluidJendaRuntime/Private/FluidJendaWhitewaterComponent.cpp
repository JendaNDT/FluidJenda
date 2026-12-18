#include "FluidJendaWhitewaterComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "RHI.h"

namespace
{
void PushSamples(UNiagaraComponent* System, FName Positions, FName Radii,
                 const std::vector<FluidJenda::OpticalPoint>& Samples, FVector Origin)
{
    TArray<FVector> Locations;
    TArray<float> Sizes;
    Locations.Reserve(static_cast<int32>(Samples.size()));
    Sizes.Reserve(static_cast<int32>(Samples.size()));
    for (const auto& Sample : Samples)
    {
        const auto P = Sample.position;
        Locations.Add(Origin + FVector(P.x, P.y, P.z) * 100.);
        Sizes.Add(static_cast<float>(Sample.radius * 100.));
    }
    UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(System, Positions, Locations);
    UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayFloat(System, Radii, Sizes);
}
}

void UFluidJendaWhitewaterComponent::Observe(const FluidJenda::Region& Area)
{
    check(IsInGameThread());
    Visuals.Observe(Area);
}

bool UFluidJendaWhitewaterComponent::Present(const FluidJenda::Region& Area, FVector WorldOriginCm)
{
    check(IsInGameThread());
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_Whitewater);
    if (!Area.grid || !Area.foam || WorldOriginCm.ContainsNaN() || MaxSamples<=0)
    {
        ClearWhitewater();
        return false;
    }
    const auto Frame = Visuals.Read(Area, FMath::Min(MaxSamples, 65536));
    const int32 Width = Area.grid->nx;
    const int32 Height = Area.grid->ny;
    if (Frame.cells.empty() || Width>8192 || Height>8192)
    {
        ClearWhitewater();
        return false;
    }
    if (IsValid(Effects.Get()))
    {
        const auto O = Area.origin;
        const FVector Origin = WorldOriginCm + FVector(O.x,O.y,O.z)*100.;
        PushSamples(Effects.Get(), TEXT("User.AirPositions"), TEXT("User.AirRadii"), Frame.air, Origin);
        PushSamples(Effects.Get(), TEXT("User.SprayPositions"), TEXT("User.SprayRadii"), Frame.spray, Origin);
    }
    if (!IsValid(Surface.Get())) return IsValid(Effects.Get());
    if (!Coverage || Coverage->GetSizeX()!=Width || Coverage->GetSizeY()!=Height)
    {
        Coverage = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
        if (!Coverage) return false;
        Coverage->SRGB = false;
        Coverage->Filter = TF_Nearest;
        Coverage->AddressX = TA_Clamp;
        Coverage->AddressY = TA_Clamp;
        Coverage->UpdateResource();
    }
    auto* Pixels = new uint8[Frame.cells.size()*4];
    auto Byte = [](double Value) { return static_cast<uint8>(FMath::RoundToInt(Value*255.)); };
    int32 Index=0;
    for (const auto& Cell : Frame.cells)
    {
        Pixels[Index++] = Byte(Cell.brightening);
        Pixels[Index++] = Byte(Cell.haze);
        Pixels[Index++] = Byte(Cell.coverage);
        Pixels[Index++] = 255;
    }
    // Both allocations stay alive until the render thread has copied the data.
    auto* Rect = new FUpdateTextureRegion2D(0,0,0,0,Width,Height);
    Coverage->UpdateTextureRegions(0,1,Rect,Width*4,4,Pixels,
        [](uint8* Bytes,const FUpdateTextureRegion2D* Regions) { delete[] Bytes; delete Regions; });
    Surface->SetTextureParameterValue(TEXT("FJWhitewater"), Coverage.Get());
    Surface->SetScalarParameterValue(TEXT("FJWhitewaterEnabled"), 1.f);
    return true;
}

void UFluidJendaWhitewaterComponent::ClearWhitewater()
{
    check(IsInGameThread());
    Visuals = {};
    if (IsValid(Surface.Get())) Surface->SetScalarParameterValue(TEXT("FJWhitewaterEnabled"), 0.f);
    if (IsValid(Effects.Get()))
    {
        PushSamples(Effects.Get(), TEXT("User.AirPositions"), TEXT("User.AirRadii"), {}, FVector::ZeroVector);
        PushSamples(Effects.Get(), TEXT("User.SprayPositions"), TEXT("User.SprayRadii"), {}, FVector::ZeroVector);
    }
}
