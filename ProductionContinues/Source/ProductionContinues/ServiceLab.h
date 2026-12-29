#pragma once
#include "LabSurface.h"
#include "PatchBay.h"
#include "SignalScope.h"
#include "Telepresence.h"
#include "WatchCamera.h"
#include "UObject/StrongObjectPtr.h"

class FRobot;
struct FServiceLab
{
    FWatchCamera Watch;
    FWatchCamera DockWatch;
    bool Second=false;
    AStaticMeshActor* Supply=nullptr;
    FSignalScope Scope;
    FPatchBay Patch;
    FTelepresence Remote;
    FLabSurface Panels[4];
    void Setup(FFactoryGame& Game);
    void Reset();
    void Jump(int Index,bool Prepare);
    void Tick(double Dt,bool Allow,bool Concealed,FRobot& Guard);
    bool Ready() const { return G!=nullptr; }
private:
    FFactoryGame* G=nullptr;
    TStrongObjectPtr<UTexture2D> Font;
    AStaticMeshActor* Indicators[4]={};
    int LampState[4]={-1,-1,-1,-1};
    AStaticMeshActor* Shutter=nullptr;
    bool bReleased=false;
    double Travel=0;
    FVector2D LastPoint[4]{};
    bool LastFault=false;
    double NextPaint=0;
    bool Painted=false;
    void DisplayCamera(FLabCanvas& C,bool Hot,bool Change);
    void DisplayRemote(FLabCanvas& C,bool Hot);
    void SetIndicator(int Index,int State);
};
