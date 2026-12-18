#include "FluidJendaGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "FluidJendaSubsystem.h"
#include "FluidJendaMaterial.h"
#include "UObject/UObjectGlobals.h"
#include "FluidJenda/Observations.h"
#include "FluidJenda/Region.h"
#include "FluidJenda/Whitewater.h"
#include "FluidJendaMixtureComponent.h"
#include "FluidJendaThermalComponent.h"
#include "FluidJendaSoundComponent.h"
#include "SoundExperiments.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ValleyClock.h"

struct FFluidJendaSession final : FFluidJendaSource
{
    std::unique_ptr<Lab::Valley> Scene = std::make_unique<Lab::Valley>(2);
    Lab::ValleyClock Clock;
    std::unique_ptr<SoundLab::Rig> Experiment;
    double SoundPending = 0;
    int32 NextExperiment = 0;
    int32 Profile = 0;
    FString Message;
    virtual const FluidJenda::Flow& Field() const override { return Scene->field; }

    bool Save() const
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_SaveValley);
        const auto Bytes = Scene->Encode();
        const TArray<uint8> Data(Bytes.data(), static_cast<int32>(Bytes.size()));
        return FFileHelper::SaveArrayToFile(Data, *(FPaths::ProjectSavedDir()/TEXT("Udoli.fjv")));
    }

    bool Load()
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_LoadValley);
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data, *(FPaths::ProjectSavedDir()/TEXT("Udoli.fjv"))) ||
            Data.IsEmpty() || Data.Num()>Lab::Valley::MaxBytes) return false;
        auto Restored = Lab::Valley::Decode({Data.GetData(),Data.GetData()+Data.Num()}, 2);
        if (!Restored) return false;
        Scene = std::move(Restored);
        Clock = {};
        Profile = Scene->drive.profile;
        return true;
    }

    bool Smoke(UFluidJendaSubsystem& Water)
    {
        auto* Asset = NewObject<UFluidJendaMaterial>();
        Asset->Preset = EFluidJendaPreset::Oil;
        FluidJenda::FluidMaterial Oil;
        if (!Asset->TryResolve(Oil) || Oil!=FluidJenda::FluidMaterial::Oil()) return false;
        Asset->bPhysicalViscosity = true;
        FluidJenda::ParticleSettings Settings;
        if (!Asset->ConfigureParticles(Settings) || Settings.material!=Oil ||
            !Settings.physicalViscosity) return false;
        Asset->SurfaceTensionNm = .032;
        Asset->bWetFloor = true;
        Asset->ContactAngleDeg = 65.;
        if (!Asset->ConfigureParticles(Settings) || Settings.capillarity.tensionNm!=.032 ||
            Settings.capillarity.contactAngleDeg!=65. || !Settings.capillarity.wetFloor) return false;
        Asset->Preset = EFluidJendaPreset::Custom;
        Asset->CustomDensityKgM3 = 0.;
        if (Asset->TryResolve(Oil) || Oil!=FluidJenda::FluidMaterial::Oil()) return false;

        const FVector Gauge(1900,3200,0);
        const auto Initial = Water.SampleWater(Gauge,0,0,.1);
        const auto Detailed = Water.SampleWaterDetailed(Gauge,0,0,.1,EFluidJendaSurface::Base);
        const auto Samples = Water.SampleWaterBatch({Gauge,Gauge},0,0,.1,EFluidJendaSurface::Base);
        if (Samples.Num()!=2 || Detailed.Status!=EFluidJendaStatus::Wet || !Detailed.bHasSurface ||
            Detailed.bHasWaves || Detailed.DepthCm!=Initial.DepthCm ||
            Detailed.BottomPressurePa!=Initial.BottomPressurePa || Detailed.DynamicViscosityPaS!=.001 ||
            Samples[1].SurfaceZCm!=Detailed.SurfaceZCm || Detailed.Normal.Z!=1 ||
            Water.SampleWaterDetailed(Gauge,0,0,.1,EFluidJendaSurface::WithWaves).Status!=
                EFluidJendaStatus::Invalid) return false;
        if (Initial.Status!=EFluidJendaStatus::Wet || !FMath::IsNearlyEqual(Initial.DepthCm,240.,1.e-6) ||
            Initial.MaterialId!=1 || Initial.DensityKgM3!=1000. ||
            !FMath::IsNearlyEqual(Initial.BottomPressurePa,23544.,1.e-6) ||
            Water.SampleWater(Gauge,1,0,.1).Status!=EFluidJendaStatus::Outside ||
            Water.SampleWater(Gauge,0,1,.1).Status!=EFluidJendaStatus::Stale) return false;
        Scene->Pulse();
        for (int i=0;i<10;++i) if (!Scene->Tick()) return false;
        auto Restored = Lab::Valley::Decode(Scene->Encode());
        if (!Restored || !Scene->Tick() || !Restored->Tick() ||
            Scene->Encode()!=Restored->Encode()) return false;
        const auto Budget=FluidJenda::ReadWaterBudget(Field(),Scene->initial);
        return Budget && FMath::Abs(Budget->residual)<1.e-7 && Field().crossed>0 &&
               Water.SampleWater(Gauge,0,Water.GetSimulationSeconds(),0).WaterStep>0;
    }
};

// Temporary, world-local v60 fixture. Exercise the same public path as Blueprint.
struct FFluidJendaWaveProbe final : FFluidJendaSource
{
    FluidJenda::Region Area;
    virtual const FluidJenda::Flow& Field() const override { return *Area.grid; }
    virtual FluidJenda::WaterView View() const override { return Area.View(); }

    bool Prepare()
    {
        Area.grid = std::make_unique<FluidJenda::Flow>(30,20,.03);
        for (auto& Cell : Area.grid->cells) Cell.water.h=.12;
        Area.id=42;
        Area.waves.emplace();
        return Area.waves->Reset({.9,.6,.12,24,16}) && Area.waves->AddMode(1,1,.001,.02);
    }
    bool Verify(UFluidJendaSubsystem& Water)
    {
        const FVector Gauge(115.,210.,700.);
        const auto Before = Water.SampleWaterDetailed(Gauge,0,0,0,EFluidJendaSurface::WithWaves);
        if (!Before.bHasWaves || Before.RegionId!=42 ||
            !FMath::IsNearlyEqual(Before.SurfaceZCm,712.075,1.e-7) ||
            !FMath::IsNearlyEqual(Before.WaveSpeedZCmPerSecond,1.5,1.e-7) ||
            !FMath::IsNearlyEqual(Water.SampleWater(Gauge,0,0,0).SurfaceZCm,712.,1.e-7)) return false;
        Area.foam.emplace();
        if (!Area.foam->Reset(*Area.grid) || !Area.foam->Seed(*Area.grid, 0, .00045) ||
            !Area.foam->AddAir(*Area.grid, {{.015,.015,.05},.001,.1,1.e-6})) return false;
        const auto Saved = Area.Save();
        if (Saved.empty() || !Area.Step(.01) || !Area.Restore(Saved,Area.map)) return false;
        const auto After = Water.SampleWaterDetailed(Gauge,0,0,0,EFluidJendaSurface::WithWaves);
        const auto Frame = FluidJenda::Whitewater{}.Read(Area, 1);
        if (Frame.air.size()!=1 || Frame.cells.size()!=600 ||
            !FMath::IsNearlyEqual(Frame.cells[0].coverage, .5, 1.e-7)) return false;
        auto* MixtureProbe = NewObject<UFluidJendaMixtureComponent>(&Water);
        if (!MixtureProbe->ResetTank(EFluidJendaMixture::Layers) ||
            !MixtureProbe->SampleCamera(FVector(5,5,6),5) || MixtureProbe->LayerId != 2 ||
            !FMath::IsNearlyEqual(MixtureProbe->RefractiveIndex,1.467f,1.e-5f) ||
            !MixtureProbe->SampleCamera(FVector(5,5,3),5) || MixtureProbe->LayerId != 1 ||
            !MixtureProbe->SampleCamera(FVector(5,5,8),5) || MixtureProbe->bInsideLiquid ||
            !MixtureProbe->ResetTank(EFluidJendaMixture::Honey) || !MixtureProbe->StepTank() ||
            !MixtureProbe->SampleCamera(FVector(5,5,1),5) || MixtureProbe->LayerId != 3) return false;
        auto* HeatProbe = NewObject<UFluidJendaThermalComponent>(&Water);
        if (!HeatProbe->ResetChamber(100.,0.,1.) ||
            !HeatProbe->StepChamber(333550.,0.,false,false,false) ||
            !FMath::IsNearlyEqual(HeatProbe->IceGrams,50.,1.e-6)) return false;
        const auto ThermalSave = HeatProbe->SaveChamber();
        if (!HeatProbe->StepChamber(333550.,0.,false,false,false) ||
            !HeatProbe->LoadChamber(ThermalSave) ||
            !FMath::IsNearlyEqual(HeatProbe->OpenFraction,.5,1.e-7)) return false;
        SoundLab::Rig SoundCase(SoundLab::Rain);
        FluidJenda::WaterSound TestSound;
        std::vector<std::int16_t> Block;
        for (int32 Index=0; Index<=60; ++Index)
            if (!TestSound.Submit(SoundCase.next()) || !TestSound.Render(Block)) return false;
        if (TestSound.Report().started!=1 || Block.size()!=800) return false;
        return Before.SurfaceZCm==After.SurfaceZCm && Before.Revision==After.Revision;
    }
};

AFluidJendaGameMode::AFluidJendaGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = nullptr;
    HUDClass = AFluidJendaHUD::StaticClass();
    SoundDemo = CreateDefaultSubobject<UFluidJendaSoundComponent>(TEXT("SoundDemo"));
}

void AFluidJendaGameMode::BeginPlay()
{
    Super::BeginPlay();
    Session = MakeShared<FFluidJendaSession>();
    auto* Water = GetWorld()->GetSubsystem<UFluidJendaSubsystem>();
    if (Water) Water->Attach(Session, FVector::ZeroVector);
    if (FParse::Param(FCommandLine::Get(),TEXT("FluidJendaSmoke"))) {
        bool Ok = Water && Session->Smoke(*Water);
        if (Ok) {
            const auto Fixture = MakeShared<FFluidJendaWaveProbe>();
            Ok = Fixture->Prepare();
            if (Ok) {
                Water->Attach(Fixture,FVector(100.,200.,700.));
                Ok = Fixture->Verify(*Water);
                Water->Attach(Session,FVector::ZeroVector);
            }
        }
        UE_LOG(LogTemp, Display, TEXT("FluidJendaSmoke %s"), Ok?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
    }
}

void AFluidJendaGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    Session.Reset();
    Super::EndPlay(Reason);
}

void AFluidJendaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Session) return;
    auto& S = *Session;
    auto* PC = GetWorld()->GetFirstPlayerController();
    const auto Key = [PC](const FKey& K) { return PC && PC->WasInputKeyJustPressed(K); };
    // Separate listener demo. Never step or reset the valley as a side effect.
    if (Key(EKeys::J))
    {
        SoundDemo->StopWaterSound();
        S.Experiment = std::make_unique<SoundLab::Rig>(S.NextExperiment);
        S.NextExperiment = (S.NextExperiment+1) % SoundLab::Count;
        S.SoundPending = 0;
    }
    if (Key(EKeys::H))
    {
        SoundDemo->StopWaterSound();
        S.Experiment.reset();
    }
    if (S.Experiment)
    {
        S.SoundPending += DeltaSeconds;
        for (int32 Block=0; Block<16 && S.SoundPending>=1./120.; ++Block)
        {
            const bool bFinished = S.Experiment->step>=960;
            if (bFinished || !SoundDemo->Submit(S.Experiment->next()))
            {
                if (!bFinished) S.Message = TEXT("Chyba zvukového pokusu");
                SoundDemo->StopWaterSound();
                S.Experiment.reset();
                break;
            }
            S.SoundPending -= 1./120.;
        }
    }
    if (Key(EKeys::R)) {
        S.Scene = std::make_unique<Lab::Valley>(2);
        S.Clock = {};
        S.Message.Reset();
    }
    if (Key(EKeys::K)) S.Message = S.Save()?TEXT("Uloženo"):TEXT("Chyba zápisu");
    if (Key(EKeys::L)) S.Message = S.Load()?TEXT("Načteno"):TEXT("Uložení chybí nebo je neplatné");
    auto& V = *S.Scene;
    if (Key(EKeys::SpaceBar)) S.Clock.running = !S.Clock.running;
    if (Key(EKeys::P)) { V.Pulse(); S.Clock.running = true; }
    if (Key(EKeys::B)) { V.Breach(); S.Clock.running = true; }
    if (Key(EKeys::C)) V.Ramp(0);
    if (Key(EKeys::V) && V.drive.phase!=Lab::Drive::Moving) S.Profile = 1-S.Profile;
    for (int r=0;r<2;++r)
        if (Key(r?EKeys::G:EKeys::F) && V.StartDrive(r,S.Profile)) S.Clock.running = true;
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_AdvanceValley);
    const bool Step = !S.Clock.running && Key(EKeys::N);
    if (!(Step?V.Tick():S.Clock.Frame(V,DeltaSeconds))) {
        S.Clock.running = false;
        S.Message = TEXT("Chyba kroku vody. R obnoví scénu.");
    }
}

void AFluidJendaHUD::DrawHUD()
{
    Super::DrawHUD();
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_HUD);
    const auto* Game = GetWorld()->GetAuthGameMode<AFluidJendaGameMode>();
    if (!Canvas || !Game || !Game->Session) return;
    const auto& S = *Game->Session;
    const auto& V = *S.Scene;
    const auto& F = V.field;
    const float Scale = FMath::Max(.25f,FMath::Min((Canvas->SizeX-40.f)/128.f,(Canvas->SizeY-190.f)/64.f));
    const float X = (Canvas->SizeX-128*Scale)*.5f,Y = 65.f;
    const FLinearColor Ink(.88f,.95f,.96f),Mint(.21f,.9f,.7f),Sand(.98f,.7f,.28f);
    DrawRect(FLinearColor(.01f,.025f,.035f),0,0,Canvas->SizeX,Canvas->SizeY);
    const auto Label = [&](const FString& Text,float Top,FLinearColor Color) {
        DrawText(Text,Color,X,Top,nullptr,1.1f);
    };
    Label(FString::Printf(TEXT("FluidJenda   /   Údolí      %.1f s      %s       %s"), F.time,
        S.Clock.running?TEXT("Běží"):TEXT("Pauza"),*S.Message),10,Mint);
    Label(FString::Printf(TEXT("A   Nádrž %.2f m      B   Brod %.1f cm      C   Objížďka %.1f cm      Průtok %.2f m³/s"),
        V.gaugeA,V.ford*100,V.bypass*100,V.discharge),35,Ink);
    // Cell footprints only. No interpolation across barriers.
    for (int j=0;j<F.ny;++j) for (int i=0;i<F.nx;++i) {
        const auto& C=F.cells[j*F.nx+i];
        const float Tone=static_cast<float>(FMath::Clamp(C.water.h/2.4,0.,1.));
        const FLinearColor Color=C.water.h>0?FLinearColor(.02f,.55f-.34f*Tone,.78f-.29f*Tone)
            :FLinearColor(.14f,.22f,.16f);
        const float D=Scale/static_cast<float>(F.nx/128);
        DrawRect(Color,X+i*D,Y+(F.ny-j-1)*D,D,D);
    }
    DrawRect(Sand,X+36*Scale,Y,2,64*Scale);
    if (V.breachStart>=0) {
        const float Half=Scale*static_cast<float>(1.+5.*FMath::Min(1.,(F.time-V.breachStart)/4.));
        DrawRect(Mint,X+36*Scale,Y+32*Scale-Half,2,Half*2);
    }
    for (int r=0;r<2;++r) {
        const float Road=X+(r?102:65)*Scale;
        DrawRect(V.routes[S.Profile][r].closed?Sand:Mint,Road-1,Y+8*Scale,3,48*Scale);
        if (V.drive.phase!=Lab::Drive::Idle && V.drive.route==r)
            DrawRect(Ink,Road-Scale,Y+static_cast<float>(62.-V.drive.y)*Scale,2*Scale,4*Scale);
    }
    const float Bottom=Y+64*Scale+8;
    const TCHAR* Phases[]={TEXT("Připraven"),TEXT("Jede"),TEXT("Dojel"),TEXT("Zastavil")};
    Label(FString::Printf(TEXT("Vůz %d cm   %s      Brod %s      Objížďka %s      Maximum pod koly %.2f cm"),
        S.Profile?30:20,Phases[V.drive.phase],V.routes[S.Profile][0].closed?TEXT("uzavřen"):TEXT("volný"),
        V.routes[S.Profile][1].closed?TEXT("uzavřena"):TEXT("volná"),V.drive.peak*100),Bottom,Ink);
    Label(TEXT("P   Výpust 20 s       C   Zavřít       B   Průrva       Mezerník   Pauza / běh       N   Krok"),Bottom+25,Mint);
    Label(TEXT("F   Brod      G   Objížďka      V   Vůz      K   Uložit      L   Načíst      R   Obnovit"),Bottom+50,Ink);
    const TCHAR* Sounds[]={TEXT("Déšť"),TEXT("Chůze"),TEXT("Potok"),TEXT("Vodopád"),
        TEXT("Přelévání"),TEXT("Ponor"),TEXT("Var")};
    const FString SoundStatus = S.Experiment ?
        FString::Printf(TEXT("%s   %.1f s"),Sounds[S.Experiment->mode],S.Experiment->step/120.) : FString();
    Label(FString(TEXT("J   Další zvukový pokus       H   Zastavit zvuk       "))+SoundStatus,Bottom+75,Mint);
}
