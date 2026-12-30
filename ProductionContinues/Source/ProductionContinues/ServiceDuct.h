#pragma once
#include "LabSurface.h"

// Workshop specimen. The long run uses normal ground movement, even on the incline.
class FServiceDuct
{
public:
    void Setup(FFactoryGame& Game);
    void Jump();
    void Reset();
    FString Tick(double Dt,bool Allow);
    void Animate(class FWorkerMovement& Worker,double Dt);
    bool Busy() const { return Pull>=0.; }
#if !UE_BUILD_SHIPPING
    void Test(int Step);
#endif

private:
    struct FGrate
    {
        FVector Center{};
        AStaticMeshActor* Blocker=nullptr;
        FLabParts Shutter,Bolts[4];
        double Released=0.,Slide=0.;
        bool Open() const { return Slide>=1.; }
        FVector Screw(int Index) const;
        void Pose();
    };
    FFactoryGame* G=nullptr;
    FGrate Ports[2];
    FLabParts Driver;
    FVector ToolAt{-2390,3745,96};
    bool Equipped=false,Turning=false;
    void BuildGrate(FGrate& Port);
    void BuildTools();
    FString Loosen(FGrate& Port,double Dt,bool Inside);
    bool AimingAt(FVector Target,double Width,double Height,double Reach) const;
    double Pull=-1.;
    double Idle=0.;
    int Strokes=0;
    FVector Start{};
    FRotator View{};
    void BeginClimb();
    FString Climb(double Dt);
    void EndClimb(bool Abort);
};
