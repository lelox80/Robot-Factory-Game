#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class AActor;
class FFactoryGame;
class UMaterialInterface;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
struct FOpeningMotion;

// One map-owned, movable foot marker per Type A. All positions are in world cm.
// The marker's +X is the initial look direction. An empty route guards home.
class FOpeningSentinel
{
public:
    bool Setup(FFactoryGame& Game, AActor* Body, const TArray<FVector>& Route, bool bHunter = false);
    void Reset();
    void Activate(bool bAlert = false);
    void Stop();
    // True once per confirmed strike. The scenario owns damage, death and retry.
    bool Tick(double Dt, bool bLit, bool bHidden = false);
    void HearImpact(FVector Point);
    FVector Position() const { return Feet; }
    bool IsWaking() const { return State == EState::Waking; }
    bool IsPatrolling() const { return State == EState::Patrol; }
    bool IsChasing() const { return State == EState::Chase; }
    bool HasSearchlight() const;

private:
    enum class EState : uint8 { Idle, Waking, Patrol, Chase, Investigate, Search };
    EState State = EState::Idle;
    FFactoryGame* G = nullptr;
    TStrongObjectPtr<class USoundAttenuation> Directional;
    TWeakObjectPtr<AActor> Marker;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
    TWeakObjectPtr<UStaticMeshComponent> Lens;
    TWeakObjectPtr<USpotLightComponent> Beam;
    TWeakObjectPtr<UPointLightComponent> Halo;
    TWeakObjectPtr<UMaterialInterface> StandbyGlass, AlarmGlass;
    TSharedPtr<const FOpeningMotion> Clips;
    TArray<FVector> Patrol, Path;
    FVector Feet = FVector::ZeroVector, Home = FVector::ZeroVector;
    FVector Last = FVector::ZeroVector, Goal = FVector::ZeroVector;
    FVector WaistPivot = FVector::ZeroVector, NeckPivot = FVector::ZeroVector;
    int32 Index = 0, Direction = 1, SoundIndex = 0;
    bool bFast = false, bSeeing = false, bDirect = false, bConfirmed = false;
    double HomeYaw = 0, Yaw = 0, Repath = 0, Sense = 0, Memory = 0, SweepYaw = 0;
    double Phase = 0, StrideBlend = 0, RunBlend = 0, Cooldown = 0, Strike = -1;
    double RenderIn = 0, Stalled = 0, WakeTime = 0;
    bool SetupOptics(UStaticMeshComponent* Head);
    void UpdateOptics(double WakePitch = 0., double WakeYaw = 0.);
    void Pose();
    void Sound(FName Key, float Volume, float Pitch = 1);
    void Resume();
    void Track(FVector Point, bool bChase);
    bool Sees(bool bLit) const;
    bool Clear(FVector From, FVector To) const;
    bool Ground(FVector& Next) const;
    void Plan(FVector Destination);
    double Move(FVector Destination, double Dt, double Speed);
};
