#pragma once
#include "CoreMinimal.h"

class FFactoryGame;

struct FWorkshopSwim
{
    void Setup(FFactoryGame& Game);
    bool Tick(double Dt,bool Allow);
    void Reset();
    bool Active() const { return Swimming; }
    bool Under() const { return Submerged; }
    double Air() const { return Reserve; }
    double Speed() const { return Rate; }
    bool Fast() const { return Sprint; }
    bool Drowned() const { return Reserve<=0.; }

private:
    FFactoryGame* G=nullptr;
    bool Swimming=false,Submerged=false,Sprint=false;
    double Stand=0.,Reserve=1.,Rate=0.,Pull=-1.;
    FVector Velocity{},Start{},Landing{};
    void Enter();
    void Leave();
    void Stroke(double Dt);
    void Climb(double Dt);
};
