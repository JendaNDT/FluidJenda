#include "TankView.h"
#include "FluidJendaVolumeComponent.h"
#include "Engine/World.h"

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
