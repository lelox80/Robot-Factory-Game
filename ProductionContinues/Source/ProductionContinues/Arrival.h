#pragma once
#include "FactoryGame.h"
#include "WorkerMovement.h"
#include "Stations.h"

class FArrival final : public FFactoryGame
{
  public:
    bool Setup() override;
#if !UE_BUILD_SHIPPING
    void TestFrame(int Step) override;
#endif
    void Play(double Dt) override;
    void Action(FName Command) override;
    FString MenuValue(FName Command) const override;
    bool CanOpenMenu() const override
    {
        return Hiding.Transition<0 && !Worker.Rig.Traverse.Active();
    }

  private:
    FWorkerMovement Worker;
    FHideouts Hiding;
    TWeakObjectPtr<UStaticMeshComponent> Storage;
    double NextStorageCheck=0;
    void BindStorage();
    void ResetPlayerActions();
    bool UpdateHiding(double Dt);
    FInspectionStation Station;
    TMap<FName,AStaticMeshActor*> Fixtures;
    FTimedAction Practice;
    double PracticeTime=-1;
    void StartPractice(FName Command);
    void ClearPractice();
    void BuildPractice();
    TWeakObjectPtr<class USpotLightComponent> Torch;
    void SetupNight();
    void Visit(FName Anchor);
#if !UE_BUILD_SHIPPING
    int32 ReviewFrame = 0;
    bool bReview = false;
    void ReviewStep();
    static constexpr int32 DefaultYardFinish = 2; // Authored Storm instances use Umber Q84.
    static constexpr int32 UmberSource = 4;
    int32 YardFinish = DefaultYardFinish;
    bool bFinishReview = false;
    bool SetYardFinish(int32 Index);
    void FinishReviewStep();
#endif
    enum class EGate
    {
        Locked,
        Calling,
        Opening,
        Open,
        Closing,
        Closed
    };
    EGate Phase = EGate::Locked;
    bool bBox = false, bPower = false, bEntered = false;
    double Cover = 0, Gate = 0, Door = 0, Answer = 0, Announcement = -1, NextRattle = 0, CameraTurn = 0,
           Shelter = 0;
    int Shift = 0, Splash = -1;
    struct FCart
    {
        FName Name;
        double Side, X, Progress;
    };
    FCart Carts[2] = {{"Linen", -1, 1972, 0}, {"Crates", 1, 1956, 0}};
    TWeakObjectPtr<class UAudioComponent> Rain, Plant;
    void Reset();
    void Supply();
    void Announce();
    void SetCarts(bool Clear);
    void MovePair(FName Name, double X, double Y);
    bool Interact(bool Use);
    void Animate(double Dt, FVector Pos);
    void Weather(double Dt, FVector Pos);

    bool bLocked = false, bReleased = false, bDown = false;
    double Drop = -1, Climb = -1;
    FVector Origin;
    FRotator InitialView;
    void Lock();
    void Unlock();
    void ResetRoute();
    void Release();
    void Ladder(double Bottom);
    bool Strike(FVector Point);
    void ClimbStep(double Dt);
    FString Route(double Dt, FVector Pos);
    void DebugRoute(FName Command);

    bool bActive = false, bFailed = false, bEscaped = false;
    double Clock = 0, Evade = -1;
    FTimedAction Rescue;
    FVector Ramp(double Angle);
    void Machine(double T);
    void StartFall(FVector Start, FRotator Rotation, bool Belt = false);
    void Retry();
    void SetView(FVector Position, double Pitch, double Yaw, double Roll = 0);
    void Falling(double Previous);
    void Ride();
    void RollOff();
    void UpdateLine(double Dt);
};
