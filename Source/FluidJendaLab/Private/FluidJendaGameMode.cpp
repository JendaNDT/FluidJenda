#include "FluidJendaGameMode.h"
#include "TankView.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "FluidJendaSubsystem.h"
#include "FluidJendaMaterial.h"
#include "UObject/UObjectGlobals.h"
#include "FluidJenda/Observations.h"
#include "FluidJenda/Volume3D.h"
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
#include "ValleyView.h"

struct FFluidJendaSession final : FFluidJendaSource
{
    std::unique_ptr<Lab::Valley> Scene = std::make_unique<Lab::Valley>(2);
    Lab::ValleyClock Clock;
    TUniquePtr<FValleyView> View3D;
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

static bool VerifyVolumeTransport()
{
    struct Drop final : FluidJenda::VolumeSeed {
        FluidJenda::VolumeCell Cell(int i,int j,int k,FluidJenda::VolumeCell Value) const override
        {
            Value.alpha=(i>=2 && i<6 && j>=2 && j<6 && k==5) ? 1. : 0.;
            return Value;
        }
    } Seed;
    FluidJenda::VolumeConfig Tank;
    Tank.id=1;
    Tank.nx=Tank.ny=Tank.nz=8;
    Tank.dx=.125;
    FluidJenda::DomainWorld World;
    if (!World.Prepare({{Tank,&Seed}})) return false;
    const auto Before=World.AcquireSnapshot();
    FluidJenda::VolumeTrial Trial;
    FluidJenda::VolumeInputs Inputs;
    Inputs.mode=FluidJenda::VolumeMode::FreeSurface;
    Inputs.revision=Before->revision;
    Inputs.walls={{1,FluidJenda::MacAxis::Z,3,3,0}};
    if (!World.TryAdvance(.03,Inputs,Trial) || !World.Commit(Trial)) return false;
    const auto After=World.AcquireSnapshot();
    const auto* Grid=After->Find(1);
    return Grid && Grid->Transport().sweeps==2 && Grid->Transport().remaps>0
        && Grid->Projection().walls[0].impulsePaS==0 && Grid->Cell(3,3,4)->alpha>0
        && Before->Find(1)->Cell(3,3,4)->alpha==0
        && FMath::Abs(Grid->MassKg()-Before->Find(1)->MassKg())<1.e-9;
}

static bool VerifyVolumeAir()
{
    struct Piston final : FluidJenda::VolumeSeed {
        FluidJenda::VolumeCell Cell(int,int,int k,FluidJenda::VolumeCell Value) const override
        {
            Value.alpha=k==2 ? 1. : 0.;
            return Value;
        }
        FluidJenda::VolumeFace Face(FluidJenda::MacAxis Axis,int,int,int,FluidJenda::VolumeFace Value) const override
        {
            if (Axis==FluidJenda::MacAxis::Z && Value.areaM2) Value.speed=-.2;
            return Value;
        }
    } Seed;
    FluidJenda::VolumeConfig Tank;
    Tank.id=1; Tank.nx=Tank.ny=4; Tank.nz=5; Tank.dx=.1; Tank.gravity=0;
    FluidJenda::DomainWorld World;
    if (!World.Prepare({{Tank,&Seed}})) return false;
    FluidJenda::VolumeTrial Trial;
    FluidJenda::VolumeInputs Inputs;
    Inputs.mode=FluidJenda::VolumeMode::FreeSurface;
    Inputs.revision=World.AcquireSnapshot()->revision;
    Inputs.walls={{1,FluidJenda::MacAxis::Z,2,2,0}};
    if (!World.TryAdvance(.001,Inputs,Trial) || !World.Commit(Trial)) return false;
    const auto* Grid=World.AcquireSnapshot()->Find(1);
    const double Expected=.2/(.2/(.001*Tank.airBulkPa)+.001/100.);
    return Grid && Grid->Projection().maxPockets==1
        && FMath::Abs(Grid->Projection().walls[0].gasImpulsePaS-.001*Expected)<1.e-6;
}

static bool VerifyVolumeProjection()
{
    FluidJenda::DomainWorld World;
    FluidJenda::VolumeConfig Tank;
    Tank.id=1;
    Tank.nx=Tank.ny=Tank.nz=20;
    Tank.dx=.05;
    Tank.depthM=.5;
    if (!World.Prepare(Tank)) return false;
    auto Before=World.AcquireSnapshot();
    FluidJenda::VolumeTrial Trial;
    FluidJenda::VolumeInputs Inputs{Before->revision,FluidJenda::VolumeMode::Dynamics,{{.01,1,1}}};
    Inputs.walls={{1,FluidJenda::MacAxis::Z,10,10,0}};
    if (!World.TryAdvance(.02,Inputs,Trial) || !World.Commit(Trial)) return false;
    auto After=World.AcquireSnapshot();
    World.Reset();
    FluidJenda::VolumeProbe Reading;
    const auto* Grid=After->Find(1);
    if (!Grid || !Grid->Projection().hasFloor || Grid->Projection().steps!=2 ||
        Grid->Projection().residual>1.e-7 || Grid->Projection().peakSpeed>=.001 ||
        FMath::Abs(Grid->Projection().minFloorPa-4905.)>.01 ||
        FMath::Abs(Grid->Projection().walls[0].impulsePaS-98.1)>.001 ||
        Before->Find(1)->Cell(0,0,0)->pressurePa!=0.) return false;
    return Before->time==0 && After->events.size()==1 && After->Probe({.5,.5,.1},Reading)
        && Reading.time==.02 && Reading.cell.alpha==1 && After->Find(1)
        && FMath::Abs(After->Find(1)->MassKg()-500.)<1.e-9 && !World.Commit(Trial);
}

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
    if(GetWorld()->GetMapName().EndsWith(TEXT("Tank69"))) {
        Tank=MakeShared<FTankView>();
        Tank->Start(*this);
        return;
    }
    Session = MakeShared<FFluidJendaSession>();
    auto* Water = GetWorld()->GetSubsystem<UFluidJendaSubsystem>();
    if (Water) Water->Attach(Session, FVector::ZeroVector);
    if (FParse::Param(FCommandLine::Get(),TEXT("FluidJendaSmoke"))) {
        const bool VolumeOk=VerifyVolumeProjection();
        UE_LOG(LogTemp, Display, TEXT("FluidJendaVolume67 %s"), VolumeOk?TEXT("PASS"):TEXT("FAIL"));
        const bool TransportOk=VerifyVolumeTransport();
        UE_LOG(LogTemp, Display, TEXT("FluidJendaVolume68 %s"), TransportOk?TEXT("PASS"):TEXT("FAIL"));
        const bool AirOk=VerifyVolumeAir();
        UE_LOG(LogTemp, Display, TEXT("FluidJendaVolume68Air %s"), AirOk?TEXT("PASS"):TEXT("FAIL"));
        const bool TankOk=FTankView::Smoke(*GetWorld());
        UE_LOG(LogTemp, Display, TEXT("FluidJendaTank69 %s"), TankOk?TEXT("PASS"):TEXT("FAIL"));
        bool Ok = VolumeOk && TransportOk && AirOk && TankOk && Water && Session->Smoke(*Water);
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
        return;
    }
    if (auto* PC = GetWorld()->GetFirstPlayerController(); PC && PC->IsLocalController())
    {
        Session->View3D = MakeUnique<FValleyView>();
        if (!Session->View3D->Start(*GetWorld(), *PC, *Session->Scene))
            Session->View3D.Reset();
    }
}

void AFluidJendaGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    Tank.Reset();
    Session.Reset();
    Super::EndPlay(Reason);
}

void AFluidJendaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Tank) { Tank->Tick(DeltaSeconds); return; }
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
    if (S.View3D && S.View3D->Tour)
    {
        const int Frame=S.View3D->Tour;
        if (Frame==100) V.Pulse();
        if (Frame>=100 && Frame<190)
            for (int I=0; I<2; ++I) if (!V.Tick()) UE_LOG(LogTemp,Error,TEXT("Valley tour step failed"));
        if (Frame==190) V.Breach();
        if (Frame>=190 && Frame<225)
            for (int I=0; I<2; ++I) if (!V.Tick()) UE_LOG(LogTemp,Error,TEXT("Valley breach step failed"));
    }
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
    if (S.View3D && PC)
        S.View3D->Frame(*PC,V,DeltaSeconds,Key(EKeys::R) || Key(EKeys::L));
}

void AFluidJendaHUD::DrawHUD()
{
    Super::DrawHUD();
    TRACE_CPUPROFILER_EVENT_SCOPE(FluidJenda_HUD);
    const auto* Game = GetWorld()->GetAuthGameMode<AFluidJendaGameMode>();
    if(Canvas && Game && Game->Tank) {
        Game->Tank->Draw(*this,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    if (!Canvas || !Game || !Game->Session) return;
    const auto& S = *Game->Session;
    const auto& V = *S.Scene;
    const auto& F = V.field;
    if (S.View3D && !S.View3D->Map)
    {
        if (!S.View3D->Overlay) return;
        const float Zoom=FMath::Clamp(Canvas->SizeX/1440.f,.65f,1.35f);
        const FLinearColor Ink(.92f,.96f,.98f),Mint(.35f,.95f,.8f);
        const float Bottom=Canvas->SizeY-78*Zoom;
        DrawRect(FLinearColor(.006f,.015f,.018f,.74f),20,20,488*Zoom,65*Zoom);
        DrawText(FString::Printf(TEXT("ÚDOLÍ    /    %s    %.1f s     •     %.2f m³/s"),S.Clock.running?TEXT("BĚŽÍ"):TEXT("PAUZA"),
            F.time,V.discharge),Mint,34,20+10*Zoom,nullptr,1.25f*Zoom);
        DrawText(FString::Printf(TEXT("Nádrž  %.2f m      Brod  %.1f cm      Objížďka  %.1f cm"),
            V.gaugeA,V.ford*100,V.bypass*100),Ink,34,20+36*Zoom,nullptr,1.06f*Zoom);
        DrawRect(FLinearColor(.006f,.015f,.018f,.74f),20,Bottom,840*Zoom,60*Zoom);
        DrawText(TEXT("WASD  let     Myš  pohled     Q/E  výška     Shift  rychle     1–4  stanoviště     M  mapa     Tab  skrýt"),
            Ink,34,Bottom+9*Zoom,nullptr,1.08f*Zoom);
        DrawText(TEXT("P  výpust     B  průrva     Mezerník  pauza     R  obnovit     J/H  zvuk     K/L  uložit / načíst"),
            Mint,34,Bottom+33*Zoom,nullptr,1.08f*Zoom);
        if (!S.Message.IsEmpty()) DrawText(S.Message,Ink,34,Bottom-26*Zoom,nullptr,Zoom);
        return;
    }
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
    Label(FString(TEXT("M   Zpět do 3D       J   Další zvukový pokus       H   Zastavit zvuk       "))+SoundStatus,Bottom+75,Mint);
}
