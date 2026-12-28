#pragma once

#include "CoreMinimal.h"

// Owned by one scenario. The viewport widget never keeps the world alive.
struct FOperatingPanel
{
    bool Visible=false, S4=false, Freight=false, Cargo=false, Locked=false, Blocked=false, NearLoad=false;
    double X=0,Y=0,Height=0;
    FString Subject;
};

class FOpeningHUD
{
    TSharedPtr<class SOpeningPrompt> Prompt;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
public:
    ~FOpeningHUD();
    void Attach(UWorld* World);
    void CraneReadout(const FOperatingPanel& Readout);
    void Draw(const FString& Hint, double Hold, double Reserve, int Health, double Dt, bool Suppressed, bool Reading, bool Sight);
};
