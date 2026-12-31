#pragma once
#include "FactoryGame.h"
#include "Robot.h"
#include "Stations.h"
#include "WorkerMovement.h"
#include "ServiceLab.h"
#include "SecurityDoor.h"
#include "MemoryBench.h"
#include "ServiceDuct.h"
#include "OpeningLamp.h"
#include "FloodHall.h"
#include "WorkshopSwim.h"
#include "SwimPose.h"
#include "FloodSense.h"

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
        return Death >= 0 || Swim.Drowned();
    }
    bool CanOpenMenu() const override
    {
        return Hiding.Transition < 0 && !Worker.Rig.Traverse.Active() && !Memory.Busy() && !Duct.Busy() && !Access.Busy();
    }
    void Radar(UCanvas *Canvas) override;

  private:
    FRobot Robot;
    FServiceLab Systems;
    FSecurityDoor Access;
    FMemoryBench Memory;
    FServiceDuct Duct;
    void BuildServiceWing();
    void RestoreWing();
    void AccessHint(const FString& Text);
    TArray<TWeakObjectPtr<AStaticMeshActor>> WingWalls;
    TSharedPtr<class SWidget> ServiceHelp;
    TSharedPtr<class STextBlock> ServiceText;
    FString AccessCaption;
    bool AtFixture=false;
    void ResetAccess();
    FFloodHall Flood;
    FWorkshopSwim Swim;
    FSwimPose SwimPose;
    FFloodSense Sense;
    double Blackout=0.;
    FOpeningLamp Lamp;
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
    void TestAccess(int Step);
    void TestDive(int Step);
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
