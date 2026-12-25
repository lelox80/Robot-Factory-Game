#pragma once
#include "FactoryGame.h"

class FArrival final : public FFactoryGame
{
  public:
    bool Setup() override;
#if !UE_BUILD_SHIPPING
    void TestFrame(int Step) override;
#endif
    void Play(double Dt) override;
    void Action(FName Command) override;

  private:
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
