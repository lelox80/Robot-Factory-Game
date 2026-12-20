#pragma once
#include "FactoryGame.h"

class FRobot
{
  public:
    bool Setup(FFactoryGame &Owner);
    void Update(double Dt, bool Replay, bool Concealed);
    bool bCaught = false, bVisible = false, bHeard = false;
    int Frame = -1;
    FVector2D Position;
    double Heading = 0;
    TOptional<FVector2D> Last;
    static constexpr double HalfFOV = UE_DOUBLE_PI * 50 / 180;
    static const TArray<FBox2D> Cover;
    static double FirstBlock(FVector2D Start, FVector2D End, const TArray<FBox2D> &Boxes);

  private:
    using FPose = TArray<FTransform>;
    struct FMotion
    {
        TArray<TArray<FPose>> Cycles;
        double Stride = 0;
    };
    FFactoryGame *Game = nullptr;
    TArray<FString> Bones;
    TArray<AStaticMeshActor *> Links;
    TArray<FPose> Frames;
    TArray<int> Hits, Steps;
    TArray<UStaticMesh *> Stages;
    FMotion Walk, Run;
    bool LoadMotion(const FString &Name, FMotion *Motion);
    void Pose(const FPose &Transforms, const FTransform &Root);
    void Reset();
    void Advance(double Dt, bool Concealed);
    void Sound(FName Name, double Volume, double Pitch = 1);
    double Age = 0, Clock = 0, Phase = 0, Blend = 0, Memory = 0;
    int Stage = 0, RouteIndex = -1, StepIndex = 0;
    bool bRunning = false, bWalking = false, bTest = false;
};
