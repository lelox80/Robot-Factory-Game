#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class AStaticMeshActor;

// One input edge is accepted only after the prompt was visible for a frame.
struct FTimedAction
{
    void TickPractice(FFactoryGame &Game, double &Time, double Dt);
    double Remaining = -1;
    bool Update(double Clock, double Start, double End, bool Pressed)
    {
        const bool Success = Remaining >= 0 && Pressed;
        Remaining = !Success && Clock >= Start && Clock < End ? (End - Clock) / (End - Start) : -1;
        return Success;
    }
};

class FFieldInteractions
{
  public:
    void Setup(FFactoryGame &Game);
    FString Update(double Dt);
    void Reset(bool RestoreKits = false);
    void PickUp(int Index);
    void ReturnHeldItem();
    bool Busy() const { return Item != INDEX_NONE; }
    TFunction<bool(FVector, AActor *)> OnImpact;
    struct FThrowable
    {
        FName Name;
        FTransform Home;
        double Radius, Speed;
    };
    TArray<FThrowable> Throwables;
    TArray<FName> Kits;
    int Item = INDEX_NONE, Visible = 0;
    bool bHeld = false;
    TArray<FVector> Flight;
    TArray<TWeakObjectPtr<AStaticMeshActor>> Segments;

  private:
    FFactoryGame *G = nullptr;
    TWeakObjectPtr<AActor> ImpactActor;
    double Recover = -1, Progress = 0;
    bool CanReach(FName Name, double Aim) const;
    void Preview(const TArray<FVector> &Points);
};
