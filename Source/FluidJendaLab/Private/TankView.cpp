#include "TankView.h"
#include "TankCheckpoint.h"
#include "FluidJendaVolumeComponent.h"
#include "Async/Async.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FTankView::Start(AActor& Owner)
{
    auto& World=*Owner.GetWorld();
    PC=World.GetFirstPlayerController();
    if(!PC || !Run.Start()) { UE_LOG(LogTemp,Error,TEXT("Nádrž se nepodařilo připravit. Spusť pokus znovu.")); return; }
    auto* Rig=World.SpawnActor<AActor>();
    Field=NewObject<UFluidJendaVolumeComponent>(Rig);
    Field->RegisterComponent();
    Stream=NewObject<UProceduralMeshComponent>(Rig);
    Rig->SetRootComponent(Stream);
    Stream->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Stream->SetCastShadow(false);
    Stream->RegisterComponent();
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Tank69/M_Stream.M_Stream"));
    Stream->SetMaterial(0,Material);
    for(TActorIterator<AStaticMeshActor> It(&World);It;++It)
        if(It->ActorHasTag(TEXT("TankGate"))) Gate=*It;
    Camera=World.SpawnActor<ACameraActor>();
    auto* Lens=Camera->GetCameraComponent();
    Lens->SetConstraintAspectRatio(false);
    Lens->SetFieldOfView(52);
    auto& Post=Lens->PostProcessSettings;
    Post.bOverride_AutoExposureMethod=true;
    Post.AutoExposureMethod=AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=0;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=.35f;
    View();
    PC->SetViewTarget(Camera);
    PC->SetInputMode(FInputModeGameOnly());
    PC->SetShowMouseCursor(false);
    if(FParse::Param(FCommandLine::Get(),TEXT("TankCapture"))) Capture=60;
    Update();
    FParse::Value(FCommandLine::Get(),TEXT("TankFilmFrames="),FilmFrames);
    FilmFrames=FMath::Clamp(FilmFrames,1,Lab::TankFilm::MaxFrame);
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("TankFilmCheck"))) {
        Playing=Preview=false;
        FilmFrames=40;
        CheckTick=0;
        RecordFilm();
        return;
    }
#endif
    if(FParse::Param(FCommandLine::Get(),TEXT("TankFilmPlay"))) OpenFilm(true);
    UE_LOG(LogTemp,Display,TEXT("Tank69 ready: gate=%d material=%d"),Gate!=nullptr,Material!=nullptr);
}

FTankView::~FTankView()
{
    if(Pending.IsValid()) Pending.Wait();
    StopRecording=true;
    if(Recording.IsValid()) Recording.Wait();
}

void FTankView::Preset(int Index)
{
    Azimuth=Index==1 ? 17 : 0;
    Elevation=Index==1 ? 16 : Index==2 ? 3 : 86;
    Distance=Index==1 ? 595 : Index==2 ? 545 : 485;
}

void FTankView::View()
{
    const FVector Target(0,0,80);
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const double Fit=H>0 ? FMath::Max(1.,W/(1.60*H)) : 1.;
    const auto Arm=FRotator(Elevation,90.-Azimuth,0).Vector()*(Distance*Fit);
    Camera->SetActorLocationAndRotation(Target+Arm,(-Arm).Rotation());
}

void FTankView::Update()
{
    DisplayFrame=FilmFile ? Film.Position() : Run.frame;
    Field->Publish(FilmFile ? Film.Snapshot() : Run.world.AcquireSnapshot());
    const int NewLayers=Field->Acquire().Snapshot->Find(69)->Config().ny;
    if(NewLayers!=Layers) {
        Slice=int((Slice+.5)*NewLayers/Layers);
        Layers=NewLayers;
    }
    if(Gate) Gate->SetActorLocation(FVector(-45,0,DisplayFrame ? 129 : 99));
    Mesh();
}

void FTankView::Complete()
{
    if(!Pending.IsValid()) return;
    auto Result=Pending.Get();
    Pending=TFuture<FluidJenda::StepResult>();
    if(!Result) {
        Playing=Preview=false;
        Notify(TEXT("Výpočet se zastavil. Poslední stav zůstal zachovaný. Klávesou R obnov nádrž."));
        UE_LOG(LogTemp,Error,TEXT("Nádrž, krok %d, důvod selhání výpočtu: %s"),Run.frame,UTF8_TO_TCHAR(Result.reason));
        return;
    }
    Update();
    if(Preview && Run.frame>=Lab::TankRun::Preview) {
        Playing=Preview=false;
        UE_LOG(LogTemp,Display,TEXT("Tank69 preview at %d"),Run.frame);
    }
}

void FTankView::File(bool Save)
{
    using Archive=Lab::TankCheckpoint;
    auto Path=FPaths::ProjectSavedDir()/TEXT("Tank69.fj69");
    bool Ok=false;
    if(Save) {
        auto Words=Archive::Save(Run);
        const auto Tmp=Path+TEXT(".tmp");
        Ok=FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Words.data()),int32(Words.size()*8)),*Tmp)
            && IFileManager::Get().Move(*Path,*Tmp,true);
    } else if(IFileManager::Get().FileSize(*Path)==Archive::Count*8) {
        TArray<uint8> Bytes;
        if(FFileHelper::LoadFileToArray(Bytes,*Path) && Bytes.Num()==Archive::Count*8) {
            std::vector<std::uint64_t> Words(Archive::Count);
            FMemory::Memcpy(Words.data(),Bytes.GetData(),Bytes.Num());
            Ok=Archive::Load(Run,Words);
            if(Ok) Update();
        }
    }
    if(Ok) Notify(Save ? TEXT("Stav nádrže uložen.") : TEXT("Stav nádrže obnoven."));
    else Notify(Save ? TEXT("Uložení selhalo. Nádrž se nezměnila. Zkontroluj místo na disku.")
                     : TEXT("Stav nelze načíst. Nádrž se nezměnila. Zkontroluj soubor Tank69.fj69."));
    UE_LOG(LogTemp,Display,TEXT("Tank69 file %s at %d"),*Message,DisplayFrame);
}

void FTankView::Tick(float Dt)
{
    if(!Field) return;
#if !UE_BUILD_SHIPPING
    if(CheckTick>=0) { CheckFilm(); return; }
#endif
    Notice-=Dt;
    if(Pending.IsValid() && Pending.IsReady()) Complete();
    const auto Key=[this](FKey K){ return PC->WasInputKeyJustPressed(K); };
    const auto Down=[this](FKey K){ return PC->IsInputKeyDown(K)?1.:0.; };
    if(Key(EKeys::Tab)) Overlay=!Overlay;
    if(Key(EKeys::V)) { Visible=!Visible; Mesh(); }
    if(Key(EKeys::C)) { Cut=!Cut; Visible=true; Mesh(); }
    Slice=FMath::Clamp(Slice+int(Key(EKeys::PageUp))-int(Key(EKeys::PageDown)),0,Layers-1);
    if(Key(EKeys::One) || Key(EKeys::B)) Preset(1);
    if(Key(EKeys::Two) || Key(EKeys::F)) Preset(2);
    if(Key(EKeys::Three)) Preset(3);
    Azimuth+=(Down(EKeys::Right)-Down(EKeys::Left))*55*Dt;
    Elevation=FMath::Clamp(Elevation+(Down(EKeys::Up)-Down(EKeys::Down))*42*Dt,1.,86.);
    Distance=FMath::Clamp(Distance+25*(int(Key(EKeys::MouseScrollDown))-int(Key(EKeys::MouseScrollUp))),125.,900.);
    View();
    if(Capture>0 && !Preview && --Capture==0)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Tank69.png"),true,false);
    if(Key(EKeys::P))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Tank69View.png"),true,false);
    if(Recording.IsValid() || FilmFile || Key(EKeys::J) || Key(EKeys::Z)) {
        TickFilm(Dt);
        return;
    }
    const bool Step=Key(EKeys::N),Reset=Key(EKeys::R),Replay=Key(EKeys::G),Pause=Key(EKeys::SpaceBar);
    const bool Save=Key(EKeys::K),Load=Key(EKeys::L);
    if(Step || Reset || Replay || Pause || Save || Load) {
        Complete();
        Playing=Replay || (Pause && !Playing);
        Preview=false;
        Clock=0;
        if(Reset || Replay) { if(Run.Start()) Update(); }
        else if(Save || Load) File(Save);
    }
    // Never skip simulation frames. At most one solver job writes Run.
    // The renderer and all queries use the last published immutable state.
    if(Playing) Clock=FMath::Min(.04,Clock+Dt*.25);
    if(!Pending.IsValid() && (Step || (Playing && Clock>=Lab::TankRun::Dt))) {
        Clock=FMath::Max(0.,Clock-Lab::TankRun::Dt);
        Pending=Async(EAsyncExecution::ThreadPool,[this](){ return Run.Step(); });
    }
}

