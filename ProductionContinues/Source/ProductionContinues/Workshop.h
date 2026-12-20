#pragma once
#include "FactoryGame.h"
#include "Robot.h"

class FWorkshop final : public FFactoryGame
{
  public:
    bool Setup() override;
#if !UE_BUILD_SHIPPING
    void TestFrame(int Step) override;
#endif
    void Play(double Dt) override;
    void Action(FName Command) override;
    bool HasDied() const override
    {
        return Death >= 0;
    }
    bool CanOpenMenu() const override
    {
        return Transition < 0;
    }
    void Radar(UCanvas *Canvas) override;

  private:
    FRobot Robot;
    TMap<FName, UMaterialInterface *> Frames;
    FName Phase = "Travel", Finding = "Full";
    int Count = 0, Locker = -1;
    double Elapsed = 0, Transition = -1, Death = -1;
    bool bHidden = false, bRestart = false;
    FVector ReturnLocation, Seat;
    FRotator ReturnView, StartView;
    void Station(double Dt, bool Blocked);
    int TargetLocker() const;
    void Begin(int Index);
    void Leave();
    void Animate(double Dt);
    void DeathScreen(double Dt);
    bool Workshop(double Dt);
};
