#pragma once
#include "LabSurface.h"
#include "PatchBay.h"
#include "SignalScope.h"
#include "Telepresence.h"
#include "WatchCamera.h"
#include "VideoInstrument.h"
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
    FVideoInstrument Video[2];
    void HideHelp();
    void Setup(FFactoryGame& Game,FRobot& Guard);
    void Install(FFactoryGame& Game,int Index,const FTransform& Mount);
    void Reset();
    void Jump(int Index,bool Prepare);
    void Tick(double Dt,bool Allow,bool Concealed,FRobot* Guard,bool Incoming=true);
    bool Ready() const { return G!=nullptr; }
private:
    FFactoryGame* G=nullptr;
    TStrongObjectPtr<UTexture2D> Font;
    AStaticMeshActor* Indicators[4]={};
    int LampState[4]={-1,-1,-1,-1};
    AStaticMeshActor* Shutter=nullptr;
    double Travel=0;
    TWeakObjectPtr<USceneCaptureComponent2D> Preview;
    TSharedPtr<class SWidget> HelpLayer;
    TSharedPtr<class STextBlock> HelpText;
    void Help(const TCHAR* Caption);
    double NextPaint=0;
    bool WasPowered=false;
    bool Painted=false;
    void SetIndicator(int Index,int State);
};
