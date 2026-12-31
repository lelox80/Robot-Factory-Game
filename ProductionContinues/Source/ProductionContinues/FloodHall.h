#pragma once
#include "CoreMinimal.h"
#include "FloodSpray.h"

class FFactoryGame;
class AActor;

struct FFloodHall
{
    static constexpr double StartX=-3830., EndX=-7330., CenterY=3555., HalfWidth=480., WaterZ=-50.;
    void Setup(FFactoryGame& Game);
    // Impact is a one-frame impulse at the waterline, 0 for no new splash.
    void Tick(double Time,bool Under,double Impact=0.);
    void Reset() { Spray.Reset(); }
    bool Spraying() const { return Spray.Active(); }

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
    FFloodSpray Spray;
    FFactoryGame* G=nullptr;
};
