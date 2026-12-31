#pragma once
#include "FactoryGame.h"

class FHideouts;

class FRobot
{
  public:
    bool Setup(FFactoryGame &Owner, FHideouts &Hideouts);
    void HearImpact(FVector Point);
    struct FSecurityDoor* Passage=nullptr;
    void BeginDoorDrill();
    void EndDoorDrill();
    bool Drilling() const { return Drill; }
    void WitnessEntry(int Index);
    // A listener in a different medium still hears the guard faintly.
    float ListenerGain = 1.f;
    double Vigilance = 0;
    int SearchLocker = INDEX_NONE;
    bool bInvestigating = false;
    void CancelSearch();
    void Update(double Dt, bool Replay, bool Concealed);
    bool TakeControl();
    void ReleaseControl();
    bool Controlled() const { return bControlled; }
    // Local X is forward, Y is right. Yaw is an absolute world angle.
    void Pilot(double Dt, FVector2D LocalForwardRight, double YawDegrees);
    FTransform SensorTransform() const;
    bool bCaught = false, bVisible = false, bHeard = false;
    int Frame = -1;
    FVector2D Position;
    double Heading = 0;
    TOptional<FVector2D> Last;
    static constexpr double HalfFOV = UE_DOUBLE_PI * 50 / 180;
    TArray<FBox2D> Cover;
    double SightFraction(FVector End) const;
    double Floor = 0;
    bool CanNavigate(FVector From, FVector To) const;

  private:
    using FPose = TArray<FTransform>;
    struct FMotion
    {
        TArray<TArray<FPose>> Cycles;
        double Stride = 0;
    };
    FFactoryGame *Game = nullptr;
    FHideouts *Hiding = nullptr;
    double SearchTime = 0, Pause = 0;
    bool bWitnessed = false;
    void ApproachLocker(int Index);
    FTransform Hinge, StartPose;
    TArray<FVector> Patrol, Path;
    FVector Goal = FVector::ZeroVector;
    double Repath = 0, LastFloor = 0;
    FVector Waypoint(FVector Destination, double Dt);
    TArray<FString> Bones;
    TArray<AStaticMeshActor *> Links;
    AStaticMeshActor *Head = nullptr;
    FVector SensorMount = FVector::ZeroVector;
    bool bControlled = false, bHidHead = false;
    void ClearIntent();
    TArray<FPose> Frames;
    TArray<int> Hits, Steps;
    TArray<UStaticMesh *> Stages;
    FMotion Walk, Run;
    bool LoadMotion(const FString &Name, FMotion *Motion);
    void Pose(const FPose &Transforms, const FTransform &Root);
    void PoseDoor(AStaticMeshActor *Door, int At);
    void MoveRig(double Dt, double Moved, double OldHeading, bool Changed);
    bool GroundAt(FVector2D Point, FHitResult &Ground) const;
    void Reset();
    void Advance(double Dt, bool Concealed);
    bool AtPassage(double Dt,FVector2D Next,bool Pursuing);
    double BlowTime=0;
    bool Drill=false;
    void Sound(FName Name, double Volume, double Pitch = 1);
    double Age = 0, Clock = 0, Phase = 0, Blend = 0, Memory = 0;
    int Stage = 0, RouteIndex = -1, StepIndex = 0;
    bool bRunning = false, bWalking = false, bTest = false;
};
