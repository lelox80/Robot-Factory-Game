#pragma once
#include "CoreMinimal.h"
#include "WorkerRig.h"
class FFactoryGame;
class USpotLightComponent;
class FWorkerMovement
{
  public:
    void Setup(FFactoryGame &Game);
    void RefillSprint();
    bool Enabled() const { return G != nullptr; }
    void Update(double Dt, bool Concealed, bool Drill);
    bool GripFromWater() { return TryJump(true); }
    bool Action(FName Command);
    FString Value(FName Command) const;
    void Animate(double Dt, bool Concealed);
    FWorkerRig Rig;
  private:
    FFactoryGame *G = nullptr;
    TWeakObjectPtr<USpotLightComponent> Light;
    double GripEnergy = 0;
    bool TryJump(bool FromWater);
    void UpdateGripEnergy(double Dt);
    double JumpHeight = 80, Landing = 0, DownSpeed = 0, RunUntil = -1;
    double Bob = 1, Rate = 1;
    bool bDebug = false, bSlow = false;
};
