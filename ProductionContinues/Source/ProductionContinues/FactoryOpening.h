#pragma once
#include "FactoryGame.h"
#include "WorkerMovement.h"
#include "Stations.h"
#include "OpeningLamp.h"
#include "OpeningSentinel.h"

class FFactoryOpening final : public FFactoryGame
{
  public:
    bool Setup() override;
    void Play(double Dt) override;
    void Action(FName Command) override;
    FString MenuValue(FName Command) const override { return Worker.Value(Command); }
    bool CanOpenMenu() const override
    {
        return Climbing<0 && Hideouts.Transition<0 && !Worker.Rig.Traverse.Active();
    }
    bool HasDied() const override { return Dead>0; }
#if !UE_BUILD_SHIPPING
    void TestFrame(int Frame) override;
    void Review();
    void WalkTest();
    void AudioTest(int Frame);
    int Leg=0, LastArrival=0;
    bool JumpIssued=false;
    int ShotFrame=0;
#endif
  private:
    FWorkerMovement Worker;
    FHideouts Hideouts;
    FOpeningLamp Lamp;
    FOpeningSentinel Units[4];
    TWeakObjectPtr<class UAudioComponent> Rain, Hum, Air, Winch, Wake;
    TArray<TStrongObjectPtr<USoundBase>> LocalSounds;
    TArray<TWeakObjectPtr<AActor>> Grid;
    TMap<FName,FTransform> Base;
    FVector Pos(FName Key) const { return Base.FindChecked(Key).GetLocation(); }
    FVector Feet() const { return Pawn->GetActorLocation()-FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()); }
    bool Near(FName Key, double Radius=220.) const;
    void JumpTo(int Index);
    void Fixtures();
    void GridPower(bool Power);
    void Environment(double Dt);
    void Advance(double Dt);
    void BeginClimb(int Index);
    void Climb(double Dt);
    void Notice(const TCHAR *Line,double Duration=3.);
    void Hurt(int Loss);
    FString Use(bool Press);
    void Atmosphere(FName At, FName Effect, float Volume, float Pitch);
    FVector Footing;
    int Climbing=-1, Checkpoint=0, LastStep=0;
    bool Entry=false, Roof=false, Fallen=false, OnBelt=false, Open=false, Awake=false;
    bool Safe=false, Dark=false, Fuse=false, Hoisting=false, Clear=false, ReadPhone=false;
    double Door=0, Lift=0, Cart=0, Shutter=0, Collapse=0, Seal=0, Progress=0, Dead=0, Warn=0;
    double NextNoise=0, NoticeUntil=0, WeatherMix=0, Rumble=0, Trip=-10;
    FString Message;
};
