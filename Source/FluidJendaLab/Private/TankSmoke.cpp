#include "TankView.h"
#include "FluidJendaVolumeComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

namespace {
bool CheckFields(UWorld& First,UWorld& Second)
{
    auto* A=NewObject<UFluidJendaVolumeComponent>(First.SpawnActor<AActor>());
    auto* B=NewObject<UFluidJendaVolumeComponent>(Second.SpawnActor<AActor>());
    A->RegisterComponent();
    B->RegisterComponent();
    if(A->GetWorld()==B->GetWorld()) return false;
    Lab::TankRun Left,Right;
    if(!Left.Start() || !Right.Start()) return false;
    const FVector Offset(-250,-720,-18);
    B->Publish(Right.world.AcquireSnapshot(),Offset,10);
    const auto Still=B->Acquire();
    FluidJenda::VolumeProbe P;
    if(!Still.Read(Offset+FVector(-10,0,6.375),P) ||
       FMath::Abs(P.cell.pressurePa-9810*.075*8.5)>1.e-6 || P.velocity.z!=0) return false;
    for(int I=0;I<Lab::TankRun::Preview;++I) if(!Left.Step()) return false;
    A->Publish(Left.world.AcquireSnapshot());
    auto Jet=A->Acquire();
    TArray<FVector> Locations{{-26.25,-3.75,26.25},{-26.25,-3.75,63.75}};
    TArray<FluidJenda::VolumeProbe> Out;
    if(!Jet.ReadMany(Locations,Out) || Out.Num()!=2 || Out[0].cell.alpha>.01 ||
       Out[1].cell.alpha<.5 || Out[1].velocity.z>=0) return false;
    for(int I=0;I<2;++I) {
        if(!Jet.Read(Locations[I],P) || P.revision!=Out[0].revision || P.revision!=Out[I].revision ||
            P.cell.pressurePa!=Out[I].cell.pressurePa || P.cell.alpha!=Out[I].cell.alpha ||
            (P.velocity-Out[I].velocity).SquaredLength()!=0) return false;
    }
    if(!Left.Start()) return false;
    A->Publish(Left.world.AcquireSnapshot());
    return !A->IsCurrent(Jet) && B->IsCurrent(Still) && Jet.Read(Locations[1],P)
        && P.velocity.z<0 && A->Acquire().Read(Locations[1],P) && P.cell.alpha==0;
}
}

bool FTankView::Smoke(UWorld& First)
{
    UWorld::InitializationValues Init;
    Init.AllowAudioPlayback(false).CreateAISystem(false).CreateNavigation(false).ShouldSimulatePhysics(false);
    UWorld* Other=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Init);
    if(!Other) return false;
    const bool Ok=CheckFields(First,*Other);
    Other->DestroyWorld(false);
    return Ok;
}

#if !UE_BUILD_SHIPPING
// Samostatný běh -TankFilmCheck. Obě kamery čtou tentýž soubor.
void FTankView::CheckFilm()
{
    if(Recording.IsValid()) {
        if(!Recording.IsReady()) return;
        TickFilm(0);
        Notice=0;
    }
    const auto Finish=[this](bool Ok) {
        FilmFile.Reset();
        IFileManager::Get().Delete(*FilmPath);
        UE_LOG(LogTemp,Display,TEXT("TankFilmCheck %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
    };
    // Po obou přehráních vrať živou nádrž a pořiď srovnatelný záběr.
    if(CheckTick>=160) {
        if(CheckTick==160) {
            FilmFile.Reset();
            Preset(2);
            View();
            Update();
        }
        if(Run.frame<30) {
            if(!Run.Step()) { Finish(false); return; }
            Update();
        }
        if(CheckTick==220)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Automation/Tank69/Hra.png"),true,false);
        if(++CheckTick==240) Finish(Layers==12 && DisplayFrame==30 && !FilmFile);
        return;
    }
    if(!FilmFile || Film.Last()!=40 || Run.frame || Pending.IsValid() || !Gate ||
       Layers!=24 || Field->Acquire().Snapshot->Find(69)->Config().dx!=.0375) {
        Finish(false);
        return;
    }
    const bool Top=CheckTick>=80;
    const int Tick=CheckTick++%80;
    const int Fps=Top ? 120 : 30;
    const int Steps=Fps*3/10;
    if(Tick==0) {
        Preset(Top?3:2);
        View();
        Clock=0;
        Playing=true;
        if(!SeekFilm(0)) { Finish(false); return; }
    }
    if(Tick<Steps) {
        AdvanceFilm(1.f/Fps);
        const auto State=Field->Acquire().Snapshot;
        const int Frame=(Tick+1)*100/Fps;
        const bool Opened=Frame>0 && Tick*100/Fps==0;
        if(!Playing || DisplayFrame!=Frame || State->time!=Frame*Lab::TankRun::Dt ||
           State->events.size()!=(Opened?1u:0u) || Gate->GetActorLocation().Z!=(Frame?129:99)) {
            Finish(false);
            return;
        }
    }
    if(Tick==Steps) Playing=false;
    if(Tick==60) {
        const FString Name=Top ? TEXT("Shora.png") : TEXT("Celne.png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Automation/Tank69")/Name,true,false);
    }
    if(Top && Tick==79 && (!SeekFilm(40) || !SeekFilm(0))) Finish(false);
}
#endif
