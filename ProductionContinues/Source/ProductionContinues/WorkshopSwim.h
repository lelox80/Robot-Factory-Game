#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class FWorkerMovement;

struct FWorkshopSwim
{
    void Setup(FFactoryGame& Game,FWorkerMovement& Movement);
    bool Tick(double Dt,bool Allow);
    void Reset();
    bool Active() const { return Swimming; }
    bool Climbing() const { return Pulling; }
    double EntryIntensity() const { return Impact; }
    bool Under() const { return Submerged; }
    double Air() const { return Reserve; }
    double Speed() const { return Rate; }
    bool Fast() const { return Sprint; }
    bool Drowned() const { return Reserve<=0.; }

private:
    FFactoryGame* G=nullptr;
    FWorkerMovement* Worker=nullptr;
    bool Swimming=false,Submerged=false,Sprint=false,Pulling=false,WaitRelease=false;
    double Stand=0.,Reserve=1.,Rate=0.,Impact=0.;
    FVector Velocity{};
    void Enter();
    void Leave();
    void Stroke(double Dt);
};
