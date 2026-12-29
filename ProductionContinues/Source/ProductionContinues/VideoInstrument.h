#pragma once
#include "LabSurface.h"

// The glass feeds a small CRT inset into a printed, lit fascia. All controls
// and the meter needle sit in front of this plane and have their own pivots.
struct FVideoInstrument
{
    void Setup(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing,bool IsRemote);
    void Pose(double Dt,bool Second,bool Power,bool Broken,double Level);
    void Print(FLabCanvas& C,UTexture* Picture) const;
    enum class EControl { None, Bench, Dock, Lever };
    EControl Hit(const FLabInput& Input) const;
    FVector2D Target(EControl Key) const;
    double Depth(EControl Key) const { return Key==EControl::Lever?6.6:3.2; }
private:
    bool Remote=false;
    FTransform Frame=FTransform::Identity;
    FLabParts Needle,Lever,Keys[2];
    AStaticMeshActor* Pilot=nullptr;
    FFactoryGame* G=nullptr;
    int Light=-1;
    double Swing=0,Select=0,Value=0;
};
