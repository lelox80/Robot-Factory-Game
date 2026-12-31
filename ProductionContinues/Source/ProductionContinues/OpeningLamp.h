#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class UCameraComponent;
class USpotLightComponent;

// Configure the pawn light before Worker.Setup so the existing L key, menu
// and movement code continue to operate on a single component.
class FOpeningLamp
{
  public:
    void Setup(FFactoryGame &Game);
    void Reset();
    void Tick(double Dt);
    bool Ready() const;
    double LagDegrees() const { return Lag; }

  private:
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<USpotLightComponent> Beam;
    FQuat Aim = FQuat::Identity, LastTarget = FQuat::Identity;
    FVector LastEye = FVector::ZeroVector;
    double Lag = 0;
    bool bTracking = false;
};
