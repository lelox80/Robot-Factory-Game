#pragma once
#include "CoreMinimal.h"

// Layer over a fresh WorkerRig pose, including on dry frames during release.
struct FSwimPose
{
    void Animate(class FFactoryGame& Game, double Dt, bool Active, bool Under, double Speed, bool Fast);

  private:
    FVector LastPosition = FVector::ZeroVector;
    double Weight = 0, Phase = 0, Drive = 0, Crawl = 0, Depth = 0, Rise = 0;
};
