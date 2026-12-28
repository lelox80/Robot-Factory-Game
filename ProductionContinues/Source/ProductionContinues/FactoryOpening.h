#pragma once
#include "FactoryGame.h"
#include "WorkerMovement.h"
#include "Stations.h"
#include "OpeningLamp.h"
#include "OpeningHands.h"
#include "OpeningCrane.h"
#include "OpeningSentinel.h"
#include "OpeningHUD.h"
#include "OpeningRecovery.h"

class FFactoryOpening final : public FFactoryGame
{
  public:
    ~FFactoryOpening() override;
    bool Setup() override;
    void Play(double Dt) override;
    void Action(FName Command) override;
    FString MenuValue(FName Command) const override { return Worker.Value(Command); }
    bool CanOpenMenu() const override
    {
        return !Recovery.Active() && Climbing<0 && Hideouts.Transition<0 && !Worker.Rig.Traverse.Active();
    }
    bool HasDied() const override { return Dead>0; }
#if !UE_BUILD_SHIPPING
    void TestFrame(int Frame) override;
    void Review();
    void WalkTest();
    void AudioTest(int Frame);
    void IntroReview();
    void AimThrow();
    void TransferTest(int Frame,bool Wait);
    int Leg=0, LastArrival=0, ClearFrame=0, CrossFrame=0, InsideFrame=0;
    bool JumpIssued=false;
    int ShotFrame=0;
#endif
  private:
    FWorkerMovement Worker;
    FOpeningCrane Crane;
    TWeakObjectPtr<class UTextRenderComponent> CabPlate;
    TWeakObjectPtr<class USpotLightComponent> Downlight;
    TWeakObjectPtr<class UPointLightComponent> SpreaderLamp;
    bool Driving=false, InMotion=false, InitialFlatBase=false, InitialWalkOff=false;
    double NextBrake=0, NextRattle=0, NextStrike=0, NextHoist=0;
    int32 BeamHits=0;
    bool SetupCab();
    bool InCab() const;
    void Pilot(bool Active);
    void UpdateCab(double Dt);
    void BridgeImpact(const FVector& Before,const FVector& After);
    void SetCabLabel();
    void MotorCue(bool Started);
    bool AwaitIntake=false;
    void ResetCab(bool Intake=false);
#if !UE_BUILD_SHIPPING
    int BayLeg=0, BayMode=0, BayAt=0, CabShotFrame=0;
    int StrikesBefore=0, BayStage=0;
    bool InBayWalk=false;
    void CheckCrawl(int Frame);
    void CheckCrane(int Frame);
    void WalkBay();
    void CraneReview();
    void DriveTest(int Frame);
    void BenchLift();
#endif
    FOpeningHands Hands;
    FHideouts Hideouts;
    FOpeningLamp Lamp;
    static constexpr int GuardIds[] = {0,1,3};
    FOpeningSentinel Units[UE_ARRAY_COUNT(GuardIds)];
    FOpeningHUD HUD;
    FOpeningRecovery Recovery;
    TWeakObjectPtr<class UTextRenderComponent> PanelLabel;
    bool LookingAtScreen=false, Unbraced=false, Revealed=false, Transfer=false;
    double TransferTime=0;
    bool ReadingSlip=false, RadioMuted=true;
    bool AnnexOpen=false, Sealing=false;
    double SwingDoor=0, LeverTime=-1, LastSwing=-1, LastLever=-1;
    double Interlock=0;
    void UpdateAccess(double Dt);
    FString DoorAction(bool Press);
    void MoveAccess();
    void CheckAccess(int Frame);
    TWeakObjectPtr<class UAudioComponent> Radio;
    void UpdateStaffRoom(double Dt);
    void Runoff();
    double Unpin=0, Split=0, ExitTravel=0, VentTime=-1;
    int BridgeCount=0, LastBus=-1;
    TArray<TWeakObjectPtr<AActor>> LocalBuses[4];
    TArray<TWeakObjectPtr<class ULocalFogVolumeComponent>> Vapour;
    TArray<FName> FreightTrim[4], Barricade;
    uint8 Viewed=0;
    int DisplayLast[5]={-1,-1,-1,-1,-1};
    void InstallCircuits();
    void ApplyPower();
    void UpdateReveal(double Dt);
    void RevealGate();
    void ReleaseUnit();
    void DrawConsole(int Index,int State,bool Hot);
    FString UseConsole();
    bool Pushed=false, Powered=false, PanelTried=false, Cabinet=false, RailBlocks=false;
    double Push=0, Breaker=0, Lid=0, Drop=-1, Hold=-1, Charge=0, RestAt=0, LastReserve=6.5;
    double LastLid=-1, LastDrop=-2, LastSplit=-1, LastExitTravel=-1;
    void MoveHardware();
    bool StrikeRail(AActor* HitActor);
    bool AtLadder(int Index) const;
    void ConfigureFog();
    bool FogOverride=false;
    double StandingHalfHeight=0;
    FName HeldTask, DisplayState;
    void ReleaseRecovery();
    void Recharge(double Dt);
    void ShowHUD(const FString& Hint,double Dt,bool Suppressed=false);
    bool Facing(FName Name,double Radius,double Cone=.65) const;
    FString Entrance(bool Press,double Dt);
    TWeakObjectPtr<class UAudioComponent> Rain, Hum, Air, Winch, Wake, Underscore;
    double ScoreLevel=0;
    TArray<TStrongObjectPtr<USoundBase>> LocalSounds;
    TArray<TWeakObjectPtr<AActor>> Grid;
    TMap<FName,FTransform> Base;
    FVector Pos(FName Key) const { return Base.FindChecked(Key).GetLocation(); }
    FVector Feet() const { return Pawn->GetActorLocation()-FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()); }
    bool Near(FName Key, double Radius=220.) const;
    void JumpTo(int Index,bool Retry=false);
    void Fixtures();
    bool UnderRack() const;
    void GridPower(bool Power);
    void Environment(double Dt);
    void Advance(double Dt);
    void BeginClimb(int Index);
    void Climb(double Dt);
    void Notice(const TCHAR *Line,double Duration=3.);
    void Hurt(int Loss);
    FString Use(bool Press,double Dt=0.);
    void Atmosphere(FName At, FName Effect, float Volume, float Pitch);
    FVector Footing;
    int Climbing=-1, Checkpoint=0, LastStep=0;
    bool Entry=false, RailDown=false, Fallen=false, OnBelt=false, Open=false, Awake=false;
    bool Safe=false, Dark=false, Fuse=false, Clear=false, ReadPhone=false;
    double Door=0, Shutter=0, Collapse=0, Seal=0, Progress=0, Dead=0, Warn=0;
    double NextNoise=0, NoticeUntil=0, WeatherMix=0, Rumble=0, Trip=-10;
    FString Message;
};
