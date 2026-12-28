#pragma once

#include "CoreMinimal.h"

class APlayerController;
class FFactoryGame;
class SBackgroundBlur;
class SOpeningLids;
class UCameraComponent;
class UGameViewportClient;

// Owns the visual beat only. The scenario owns impact, input, health and sound.
class FOpeningRecovery
{
  public:
    FOpeningRecovery() = default;
    ~FOpeningRecovery();
    FOpeningRecovery(const FOpeningRecovery&) = delete;
    FOpeningRecovery& operator=(const FOpeningRecovery&) = delete;

    void Start(FFactoryGame& Game);
    void Tick(FFactoryGame& Game, double Dt);
    void Reset(FFactoryGame& Game);
    bool Active() const { return Elapsed >= 0.; }

  private:
    TWeakObjectPtr<APlayerController> Player;
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SBackgroundBlur> Blur;
    TSharedPtr<SOpeningLids> Lids;
    FTransform PreviousOffset = FTransform::Identity;
    FRotator PreviousLook = FRotator::ZeroRotator;
    FRotator Focus = FRotator::ZeroRotator;
    float PreviousFovOffset = 0.f;
    double Elapsed = -1., EyeDrop = 0.;

    void Apply();
    void Finish(bool bInterrupted);
};
