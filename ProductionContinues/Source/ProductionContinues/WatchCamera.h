#pragma once

#include "CoreMinimal.h"
#include "LabSurface.h"

class FFactoryGame;
class AActor;
class AStaticMeshActor;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UPointLightComponent;

// One fixed surveillance head. Awareness follows the human pawn, independent
// of the view target and of whether anyone is currently watching the feed.
class FWatchCamera
{
  public:
    void Setup(FFactoryGame& Game, FVector Origin, FRotator Facing);
    void Reset();
    void Update(double Dt, bool Concealed, bool ShowFeed);
    bool Impact(AActor* Hit);
    void Toggle();
    void Supply(bool Connected);
    bool Enabled() const { return bSupplied && bPowered && !bDamaged; }
    bool Broken() const { return bDamaged; }
    bool Alarm() const { return bAlarm; }
    double Exposure() const { return Charge; }
    UTextureRenderTarget2D* Feed() const;
    FVector Eye() const { return Lens; }
    FVector BodyCenter() const;
    bool Dangling() const;
    int SparkCount() const { return LiveSparks; }

  private:
    FFactoryGame* G = nullptr;
    FVector Lens = FVector::ZeroVector;
    FRotator Aim = FRotator::ZeroRotator;
    TArray<TWeakObjectPtr<AActor>> Housing;
    FVector Home = FVector::ZeroVector, Anchor = FVector::ZeroVector;
    FLabParts Leads;
    TWeakObjectPtr<UPointLightComponent> Flash;
    double FallTime = 0;
    int LiveSparks = 0;
    TWeakObjectPtr<AStaticMeshActor> Lamp;
    TWeakObjectPtr<USceneCaptureComponent2D> Sensor;
    double Charge = 0, FeedDelay = 0;
    bool bSupplied=true, bPowered = true, bDamaged = false, bAlarm = false;
    int LampState = INDEX_NONE;

    void SetPower(bool Power);
    void RefreshLamp();
    void PoseDamage();
    bool CanSee(FVector Target) const;
    void OpenFeed();
};
