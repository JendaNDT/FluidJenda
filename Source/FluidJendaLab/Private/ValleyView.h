#pragma once
#include "CoreMinimal.h"

class ACameraActor;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
namespace Lab { class Valley; }

// A read-only view of the lab. Coordinates in this class are metres until submitted to UE.
struct FValleyView
{
    bool Start(UWorld& World, APlayerController& PC, const Lab::Valley& V);
    void Frame(APlayerController& PC, const Lab::Valley& V, float Dt, bool Changed);
    bool Map = false, Overlay = true;
    int Tour = 0;
private:
    ACameraActor* Camera = nullptr;
    UProceduralMeshComponent *Water = nullptr, *Gate = nullptr;
    UMaterialInstanceDynamic* Current = nullptr;
    FVector Eye{};
    FRotator Aim{};
    int LastTick = -1;
    double DetailTime = 0;
    double Opening = -1, Failure = -2;
    void Preset(int Index);
    void Refresh(const Lab::Valley& V);
};
