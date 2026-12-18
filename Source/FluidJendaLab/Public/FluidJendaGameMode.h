#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "FluidJendaGameMode.generated.h"

struct FFluidJendaSession;
class UFluidJendaSoundComponent;

UCLASS()
class AFluidJendaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFluidJendaGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<FFluidJendaSession> Session;

    UPROPERTY(VisibleAnywhere, Category="FluidJenda")
    TObjectPtr<UFluidJendaSoundComponent> SoundDemo;
};

UCLASS()
class AFluidJendaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
