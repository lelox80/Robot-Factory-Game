#pragma once
#include "FactoryGame.h"
#include "Robot.h"
#include "Stations.h"
#include "WorkerMovement.h"
#include "ServiceLab.h"

class FWorkshop final : public FFactoryGame
{
  public:
    ~FWorkshop() override;
    bool Setup() override;
#if !UE_BUILD_SHIPPING
    void TestFrame(int Step) override;
#endif
    void Play(double Dt) override;
    void Action(FName Command) override;
    FString MenuValue(FName Command) const override { return Worker.Value(Command); }
    bool HasDied() const override
    {
        return Death >= 0;
    }
    bool CanOpenMenu() const override
    {
        return Hiding.Transition < 0 && !Worker.Rig.Traverse.Active();
    }
    void Radar(UCanvas *Canvas) override;

  private:
    FRobot Robot;
    FServiceLab Systems;
    FWorkerMovement Worker;
    TMap<FName, UMaterialInterface *> Frames;
    FInspectionStation Station;
    TArray<TWeakObjectPtr<class AFactoryTerminal>> Terminals;
    TWeakObjectPtr<class AFactoryTerminal> LineDesk;
    bool bReadMessage=false;
    void UpdateTerminals(double Dt, bool bCanUse);
    void ResetTerminals();
#if !UE_BUILD_SHIPPING
    void TestTerminal(int Step);
    void TestSystems(int Step);
#endif
    FHideouts Hiding;
    bool bHasStation = false, bHasRobot = false;
    FVector SpawnLocation;
    FRotator SpawnView;
    bool bRestart = false;
    double Death = -1, DrillTime = -1;
    FTimedAction Drill;
    TSet<FName> Scored;
    void ResetRange();
    void DeathScreen(double Dt);
    bool Workshop(double Dt);
};
