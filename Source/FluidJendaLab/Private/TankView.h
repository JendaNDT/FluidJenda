#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "TankFilm.h"
#include "GenericPlatform/GenericPlatformFile.h"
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
    TFuture<Lab::TankFilm::Result> Recording;
    std::atomic<int> Written{0};
    std::atomic<bool> StopRecording{false};
    int FilmFrames=100;
    FString FilmPath;
    Lab::TankFilm Film;
    TUniquePtr<IFileHandle> FilmFile;
    UFluidJendaVolumeComponent* Field=nullptr;
    UProceduralMeshComponent* Stream=nullptr;
    APlayerController* PC=nullptr;
    ACameraActor* Camera=nullptr;
    AActor* Gate=nullptr;
    double Azimuth=17,Elevation=16,Distance=595,Clock=0;
    int Slice=5,Layers=Lab::TankRun::Y,DisplayFrame=0,Capture=0;
    bool Playing=true,Preview=true,Cut=false,Visible=true,Overlay=true;
    FString Message;
    double Notice=0;
    void Update();
    void Mesh();
    void View();
    void Preset(int Index);
    void Complete();
    void File(bool Save);
    void RecordFilm();
    void OpenFilm(bool Latest);
    bool SeekFilm(int Frame,bool Continuous=false);
    void TickFilm(float Dt);
    void AdvanceFilm(float Dt);
    void Notify(const FString& Text);
#if !UE_BUILD_SHIPPING
    int CheckTick=-1;
    void CheckFilm();
#endif
    void Section(AHUD& HUD,float W,float H,float Scale);
};
