#pragma once
#include "CoreMinimal.h"

class AActor;
class FFactoryGame;
class UWorld;

// Only Factory Builder Walk populates this list. Generated assemblies are static.
class FBuilderLadder
{
  public:
    void Setup(UWorld *World);
    bool Active() const { return Current != INDEX_NONE; }
    FString Update(FFactoryGame &Game, double Dt);
    void Stop(FFactoryGame &Game, bool Falling = false);

  private:
    struct FRail
    {
        TWeakObjectPtr<AActor> Building;
        FVector Face, Out;
        double Height;
    };
    TArray<FRail> Rails;
    int32 Current = INDEX_NONE;
    enum class EPhase { Mount, Climb, Exit };
    EPhase Phase = EPhase::Mount;
    FVector From, To;
    FRotator View;
    double Yaw = 0, Progress = 0;
    void Transfer(FFactoryGame &Game, EPhase Next, FVector Target, FVector Facing);
};
