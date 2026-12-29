#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class ACameraActor;
class SRobotLabels;

// Only the active robot view owns an overlay. Captures and the operator view stay clean.
class FRobotRecognition
{
public:
    void Start(FFactoryGame& Game, ACameraActor* Sensor);
    void Update(double Dt);
    void Stop();
    int32 Count() const { return Visible.Num(); }
    bool HasLabel(const TCHAR* Name) const;
private:
    struct FTarget
    {
        TWeakObjectPtr<AActor> Actor;
        const TCHAR* Name;
        double Priority;
        bool Surface=false;
        double PanelDepth=0;
    };
    TArray<FTarget> Targets;
    TWeakObjectPtr<ACameraActor> Camera;
    TWeakObjectPtr<class APlayerController> Player;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
    TSharedPtr<SRobotLabels> Overlay;
    TArray<const TCHAR*,TInlineAllocator<3>> Visible;
};
