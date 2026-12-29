#pragma once
#include "CoreMinimal.h"

class AFactoryStation;
class FFactoryGame;
class FRobot;

struct FStationSet
{
    void Start(FFactoryGame& Game,FRobot* TypeA);
    void Add(AFactoryStation* Station);
    void End();
    void Reset();
    void Update(double Dt,bool Allow,bool Concealed);
    bool Driving() const;
    bool Impact(AActor* Hit);
    AActor* Owner=nullptr;
private:
    FFactoryGame* G=nullptr;
    FRobot* Pilot=nullptr;
    TArray<TWeakObjectPtr<AFactoryStation>> Units;
};
