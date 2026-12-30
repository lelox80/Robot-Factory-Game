#pragma once
#include "LabSurface.h"

// The CCTV station has momentary channel keys below its tube. The existing
// teleoperation desk has a pair of latching selectors on its front panel.
struct FVideoInstrument
{
    void Setup(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing,bool IsRemote);
    void Pose(double Dt,bool Second,bool Power,bool Broken,double Level);
    void Print(FLabCanvas& C,UTexture* Picture) const;
    enum class EControl { None, Bench, Dock, Lever, Previous, Next };
    EControl Hit(const FLabInput& Input) const;
    FVector2D Target(EControl Key) const;
    double Depth(EControl Key) const;
    void PressChannel(EControl Key);
    void ReleaseKeys();
#if !UE_BUILD_SHIPPING
    double KeyDepth(int Index) const;
#endif
private:
    void CameraDeck(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing);
    void CameraPrint(FLabCanvas& C,UTexture* Picture) const;
    double KeyTime[2]={};
    bool DockPicture=false;
    bool Remote=false;
    FTransform Frame=FTransform::Identity;
    FLabParts Needle,Lever,Keys[2];
    AStaticMeshActor* Pilot=nullptr;
    FFactoryGame* G=nullptr;
    int Light=-1;
    double Swing=0,Select=0,Value=0;
};
