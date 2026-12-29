#pragma once
#include "CoreMinimal.h"
#include "RobotRecognition.h"

class FFactoryGame;
class AStaticMeshActor;
class ACameraActor;
class SWidget;
class STextBlock;
class FRobot;

// The operator stays possessed. Only the rendered view and movement input change.
class FTelepresence
{
public:
    void Setup(FFactoryGame& Game,FVector Dock,FVector Relay,FRobot* Pilot=nullptr);
    void Standby();
    bool Select(bool TypeA);
    bool TypeA() const { return Guard && SelectGuard; }
    bool HasGuard() const { return Guard!=nullptr; }
    bool HasOptics() const;
    int32 Markers() const { return Recognition.Count(); }
    bool HasExitHint() const;
    bool Detects(const TCHAR* Label) const { return Recognition.HasLabel(Label); }
    static constexpr double LookGain=.56;
    void Reset();
    void Connect();
    void Disconnect(bool Shutdown=false);
    void Look(float DX,float DY);
    void Drive(double Dt,bool Threat);
    bool Active() const { return Live; }
    bool Restored() const { return Tripped; }
    FVector Location() const { return Position; }
    FVector Objective() const { return Switch; }
    ACameraActor* View() const { return Sensor; }
private:
    FFactoryGame* G=nullptr;
    FRobot* Guard=nullptr;
    bool SelectGuard=false;
    FRobotRecognition Recognition;
    FRotator RelayFacing=FRotator::ZeroRotator;
    FRotator PilotView=FRotator::ZeroRotator;
    bool Shift(FVector End);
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
