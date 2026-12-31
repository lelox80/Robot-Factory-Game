#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
enum class ETraverse : uint8 { None, StepUp, PullUp, Vault };

// Geometry is sampled once on takeoff. The rig and the capsule use the same ledge and clock.
struct FTraversal
{
    ETraverse Kind = ETraverse::None;
    FVector Edge, Forward;
    TFunction<double(const FHitResult&)> LedgeInset;
    double Height = 0, Phase = 0;
    int32 RequiredPresses = 4;
    double Slip = 0;
    bool Hanging() const { return Kind==ETraverse::PullUp && Phase>=Contact && Presses<RequiredPresses && !Dropping && Slip==0; }
    void BeginSlip(FFactoryGame &Game);
    bool Active() const { return Kind != ETraverse::None; }
    bool Start(FFactoryGame &Game, double JumpHeight, bool Running, bool FromWater=false);
    void Tick(FFactoryGame &Game, double Dt);
    void Stop(FFactoryGame &Game, bool Aborted);
    const TCHAR *Name() const;
    double Weight() const;

  private:
    static constexpr double Contact = .18, Catch = .27;
    int32 Presses = 0;
    double IdleTime = 0;
    bool Dropping = false, WaterStart = false;
    void AdvanceGrip(FFactoryGame &Game, double Dt);
    FVector StartPos, EndPos;
    FRotator View;
    TWeakObjectPtr<UPrimitiveComponent> Support;
    double Duration = 0, Half = 0, Speed = 0, GripDistance = 0;
    FVector Sample(double T) const;
    bool Clear(FFactoryGame &Game, FVector From, FVector To) const;
};
