#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class AActor;

struct FFloodHall
{
    static constexpr double StartX=-3830., EndX=-7330., CenterY=3555., HalfWidth=480., WaterZ=-50.;
    void Setup(FFactoryGame& Game);
    void Tick(double Time, bool Under);

private:
    struct FPool
    {
        FVector Centre;
        double Length;
        AActor* Surface;
        AActor* Reflection;
        AActor* Rings;
    };
    TArray<FPool> Pools;
    FFactoryGame* G=nullptr;
};
