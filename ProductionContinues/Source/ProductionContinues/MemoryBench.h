#pragma once

#include "LabSurface.h"
#include "UObject/StrongObjectPtr.h"

// A single cartridge travels between the failed unit, the worker and the reader.
// Playback is local to the instrument. No possession or change to the player's lens.
struct FMemoryBench
{
    void Setup(FFactoryGame& Game);
    void Reset();
    void Jump();
    bool Busy() const;
    FString Tick(double Dt,bool Allow);
#if !UE_BUILD_SHIPPING
    void Test(int Step);
#endif
private:
    enum class EStage { Installed, Pulling, Held, Loading, Ready, Playing, End };
    EStage Stage=EStage::Installed;
    FFactoryGame* G=nullptr;
    FVector Head{-2770,3275,147}, Reader{-2200,3275,147};
    FVector Slot() const { return Reader+FVector(12,8.35,-23.8); }
    FVector PlayKey() const { return Reader+FVector(-15,9.5,-23.8); }
    FLabParts Cartridge,Latch,Key;
    FLabSurface Panel;
    TStrongObjectPtr<UTexture2D> Font;
    AStaticMeshActor* Pilot=nullptr;
    TArray<AActor*> Wreck;
    FTransform Card=FTransform::Identity;
    bool HandBound=false;
    double Phase=0,ButtonTime=0;
    FRotator InitialLook=FRotator::ZeroRotator;
    FVector Lean=FVector::ZeroVector;

    void BuildUnit();
    void BuildReader();
    void BuildCartridge();
    void Pose(bool Visible);
    bool Grip(int Side,FTransform Contact,double Weight,double Pinch);
    bool Aim(FVector Point,double HalfWidth,double HalfHeight,double Range=130.) const;
    void State(EStage Next);
    void Paint();

    // Record a short staged approach once. Replays always read the same texture sequence.
    static constexpr int Count=48;
    static constexpr double Rate=9.;
    int Frame=-1;
    TWeakObjectPtr<USceneCaptureComponent2D> Lens;
    TArray<TStrongObjectPtr<UTextureRenderTarget2D>> Film;
    void Sample();
};
