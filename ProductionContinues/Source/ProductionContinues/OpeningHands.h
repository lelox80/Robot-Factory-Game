#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class UCameraComponent;
class UPoseableMeshComponent;

// First-person pose layer, evaluated after the normal worker pose and the moving fixtures.
class FOpeningHands
{
  public:
    void Update(FFactoryGame& Game, double Dt, FName HeldTask, double Charge,
                bool Unbraced, double Unpin, bool Pushed, double Push, bool Enabled);
    void Reset();
    bool Active() const { return !Object.IsNone(); }
    FName Target() const { return Object; }
    bool Planted() const { return Contact; }
    bool Pushing() const { return Contact && Moving; }

  private:
    TWeakObjectPtr<UPoseableMeshComponent> Body;
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<class UPointLightComponent> Bounce;
    TArray<FTransform> Before, Rest;
    FTransform PreviousOffset = FTransform::Identity;
    float PreviousFov = 0.f;
    FName Object;
    FVector Start = FVector::ZeroVector;
    double Reach = 0.;
    bool Contact = false, Moving = false;
    void Stop();
};
