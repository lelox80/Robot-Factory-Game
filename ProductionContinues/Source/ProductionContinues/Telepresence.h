#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class AStaticMeshActor;
class ACameraActor;
class SWidget;
class STextBlock;

// The operator stays possessed. Only the rendered view and movement input change.
class FTelepresence
{
public:
    void Setup(FFactoryGame& Game,FVector Dock,FVector Relay);
    void Reset();
    void Connect();
    void Disconnect(bool Shutdown=false);
    void Drive(double Dt,bool Threat);
    bool Active() const { return Live; }
    bool Restored() const { return Tripped; }
    FVector Location() const { return Position; }
    FVector Objective() const { return Switch; }
    ACameraActor* View() const { return Sensor; }
private:
    FFactoryGame* G=nullptr;
    FVector Home,Switch,Position;
    FRotator Rotation;
    ACameraActor* Sensor=nullptr;
    AStaticMeshActor* Chassis=nullptr;
    AStaticMeshActor* Lever=nullptr;
    AStaticMeshActor* Lamp=nullptr;
    TSharedPtr<SWidget> Overlay;
    TSharedPtr<STextBlock> Readout;
    bool Live=false, Tripped=false;
    void Pose();
    void SetRelay(bool State);
};
