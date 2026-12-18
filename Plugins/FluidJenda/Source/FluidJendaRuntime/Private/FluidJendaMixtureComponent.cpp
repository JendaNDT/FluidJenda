#include "FluidJendaMixtureComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

bool UFluidJendaMixtureComponent::ResetTank(EFluidJendaMixture Experiment)
{
    using namespace FluidJenda;
    const bool Oil = Experiment == EFluidJendaMixture::Layers || Experiment == EFluidJendaMixture::StirredOil;
    const bool Honey = Experiment == EFluidJendaMixture::Honey;
    if (!IsInGameThread() || (!Oil && !Honey && Experiment != EFluidJendaMixture::Solute)) return false;
    PairProfile Pair;
    const auto Second = Oil ? FluidMaterial::Oil() : FluidMaterial::Honey();
    if (SelectPair({FluidMaterial::Water(), Second}, Pair) != MixStatus::Ok) return false;
    const auto Initial = !Oil ? MixStart::Dissolving :
        (Experiment == EFluidJendaMixture::Layers ? MixStart::Layered : MixStart::Stirred);
    double WaterKg = Oil ? .5 : .3, OtherKg = Oil ? .18 : .1;
    if (Honey && !HoneyCharge(.3, .1, .18, WaterKg, OtherKg)) return false;
    if (LocalTank.Start(Pair, Oil ? 40 : 16, Initial, WaterKg, OtherKg) != MixStatus::Ok) return false;
    return SampleCamera(FVector(0, 0, -1), 0);
}

bool UFluidJendaMixtureComponent::StepTank()
{
    if (!IsInGameThread()) return false;
    FluidJenda::MixDrive Drive;
    if (LocalTank.Profile().kind == FluidJenda::PairKind::Solution && LocalTank.Tick() < 1200)
        Drive.stir = (LocalTank.Tick()/200)%2 ? -.048 : .048;
    return LocalTank.Step(.01, Drive);
}

bool UFluidJendaMixtureComponent::SampleCamera(FVector LocalCm, float PathCm)
{
    return Present(LocalTank, LocalCm, PathCm);
}

bool UFluidJendaMixtureComponent::Present(const FluidJenda::Mixture& Tank, FVector LocalCm, float PathCm)
{
    if (!IsInGameThread() || !Tank.Side() || LocalCm.ContainsNaN() ||
        !FMath::IsFinite(PathCm) || PathCm < 0.f) return false;
    const auto Sample = Tank.Sample({LocalCm.X*.01, LocalCm.Y*.01, LocalCm.Z*.01});
    const auto& Optics = Sample.fluid.optical;
    const auto Color = [](FluidJenda::Point3 Value) {
        return FLinearColor(float(Value.x), float(Value.y), float(Value.z), 1.f);
    };
    LayerId = int32(Sample.layer);
    bInsideLiquid = Sample.medium != FluidJenda::Medium::Outside;
    RefractiveIndex = float(Optics.index);
    Transmission = Color(Optics.Transmission(PathCm*.01));
    if (IsValid(CameraMaterial.Get()))
    {
        CameraMaterial->SetScalarParameterValue(TEXT("FJInside"), bInsideLiquid ? 1.f : 0.f);
        CameraMaterial->SetScalarParameterValue(TEXT("FJLayer"), float(LayerId));
        CameraMaterial->SetScalarParameterValue(TEXT("FJIOR"), RefractiveIndex);
        CameraMaterial->SetScalarParameterValue(TEXT("FJMassFraction"), float(Sample.otherMassFraction));
        CameraMaterial->SetScalarParameterValue(TEXT("FJOilVolume"), float(Sample.oilVolumeFraction));
        CameraMaterial->SetVectorParameterValue(TEXT("FJAbsorption"), Color(Optics.absorption));
        CameraMaterial->SetVectorParameterValue(TEXT("FJScattering"), Color(Optics.scattering));
        CameraMaterial->SetVectorParameterValue(TEXT("FJTransmission"), Transmission);
    }
    return true;
}
