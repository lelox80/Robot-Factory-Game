#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class UMaterialInterface;

class FInspectionStation
{
  public:
    bool Setup(FFactoryGame &Game);
    void Update(double Dt, bool Blocked);
    void Reset();
    void ToggleTestRun();
    FName Phase = "Travel";
    bool bHold = false, bTestRun = false;
  private:
    FFactoryGame *G = nullptr;
    TMap<FName, UMaterialInterface *> Frames;
    FName Finding = "Full";
    FName Shown;
    void Display(FName Frame);
    int Count = 0, HeadCount = 0;
    double Elapsed = 0;
};

class FHideouts
{
  public:
    void Setup(FFactoryGame &Game);
    int TargetLocker() const;
    void Begin(int Index);
    void Leave();
    void Animate(double Dt);
    double Transition = -1;
    bool bHidden = false;
    struct FLocker
    {
        TWeakObjectPtr<class USceneComponent> Door;
        FTransform Center;
        double HalfWidth = 44, Front = 42;
        void Open(double Amount) const;
    };
    TArray<FLocker> Lockers;
    int Locker = -1;
    int Checking = INDEX_NONE;
    bool bDragged = false;
    void Inspect(int Index, double Opening);
    void PullOut(FVector RobotLocation);
  private:
    FFactoryGame *G = nullptr;
    FVector ReturnLocation, Seat;
    FRotator ReturnView, StartView;
};
