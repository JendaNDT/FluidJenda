#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "TankRun.h"
class UFluidJendaVolumeComponent;
class ACameraActor;
class AHUD;
class UProceduralMeshComponent;

struct FTankView
{
    void Start(AActor& Owner);
    static bool Smoke(UWorld& First);
    void Tick(float Dt);
    void Draw(AHUD& HUD,float W,float H);
    ~FTankView();
private:
    Lab::TankRun Run;
    TFuture<FluidJenda::StepResult> Pending;
    UFluidJendaVolumeComponent* Field=nullptr;
    UProceduralMeshComponent* Stream=nullptr;
    APlayerController* PC=nullptr;
    ACameraActor* Camera=nullptr;
    AActor* Gate=nullptr;
    double Azimuth=17,Elevation=16,Distance=595,Clock=0;
    int Slice=5,DisplayFrame=0,Capture=0;
    bool Playing=true,Preview=true,Cut=false,Visible=true,Overlay=true;
    FString Message;
    double Notice=0;
    void Update();
    void Mesh();
    void View();
    void Complete();
    void File(bool Save);
    void Section(AHUD& HUD,float W,float H,float Scale);
};
