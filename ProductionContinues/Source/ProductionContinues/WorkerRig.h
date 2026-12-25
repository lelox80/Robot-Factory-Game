#pragma once
#include "CoreMinimal.h"
#include "Traversal.h"
class UPoseableMeshComponent;
class ACameraActor;
class FFactoryGame;

// The animation blueprint supplies ordinary gait and air poses. The low stances
// are solved from reference joint lengths in actor space, then blended locally.
class FWorkerRig
{
  public:
    void Setup(FFactoryGame &Game);
    void Update(double Dt, bool Concealed, double Landing, double Bob);
    void Toggle();
    FString PreviewName() const;
    void NextPreview();
    bool Third = false;
    FTraversal Traverse;
    bool Ready() const { return Body.IsValid(); }

  private:
    FFactoryGame *G = nullptr;
    TWeakObjectPtr<UPoseableMeshComponent> Body;
    TWeakObjectPtr<ACameraActor> Observer;
    struct FJoint
    {
        int32 Parent, Source;
        FTransform Rest;
        FQuat Correction;
    };
    TArray<FJoint> Bones;
    TArray<FTransform> Pose, Base;
    TMap<FName,int32> Id;
    TSet<int32> Solved;
    bool bOrbiting = false;
    int32 Preview = 0;
    double Phase = 0, Effort = 0, Orbit = 0, Elevation = 0;
    FVector Travel = FVector::ForwardVector;
    void Aim(int32 Start, int32 Child, FVector Origin, FVector End);
    void Chain(int32 A, int32 B, int32 C, FVector Target, FVector Bend);
    void LowPose(double Crawl, double Amplitude);
    void TraversePose(double Shift);
    void Camera(double Height, double Crawl, double Crouch, double Landing, double Bob);
};
