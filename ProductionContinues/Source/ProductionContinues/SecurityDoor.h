#pragma once
#include "LabSurface.h"
#include "DoorHands.h"

class ACameraActor;
class SWidget;

struct FSecurityDoor
{
    bool Setup(FFactoryGame& Game);
    void Reset();
    void Shutdown();
    void Jump(bool Barricaded=false,bool Tall=false);
    FString Tick(double Dt,bool Allow);
    bool Busy() const { return Grabbing || Rolling || Peeking(); }
    void PoseHands();
    bool Peeking() const { return Looking; }
    bool Blocks() const { return G && !Broken() && FMath::Abs(Angle)<68.; }
    bool Barred() const { return !Ruined && Slide==1.; }
    bool Obstructed() const { return !Ruined && Slide>0.; }
    bool Broken() const { return Ruined; }
    int Blows() const { return Damage; }
    bool Intersects(FVector2D From,FVector2D To,double Radius=0.) const;
    bool Strike(FVector2D From);
    void OpenForPatrol(FVector2D From);
    FVector Center() const { return Origin; }
#if !UE_BUILD_SHIPPING
    void Test(int Step);
#endif
private:
    FFactoryGame* G=nullptr;
    FVector Origin{-500,2010,0};
    AStaticMeshActor *Leaf=nullptr, *Cart=nullptr, *Cabinet=nullptr;
    ACameraActor* Scope=nullptr;
    FLabParts Frame, Skin, Lever, Rails, Cupboard, Tear[4];
    bool TallCabinet=false;
    double ParkingSide=1., ShoulderDirection=1.;
    void SelectBarricade(bool Tall);
    FVector CabinetBase(double Fraction) const;
    bool AimingAtCabinet() const;
    FString ShoulderMove(double Dt);
    void PoseShoulder();
    double PushSide() const;
    FString PushHint() const;
    void MoveBarricade(double Dt,double Direction);
    TSharedPtr<SWidget> Mask;
    bool Grabbing=false, Looking=false, Rolling=false, Ruined=false;
    bool Mouse=false, Tapped=false, Sent=false;
    double Angle=0, Goal=0, Swing=1, Hold=0, Grip=0;
    FDoorHands Hands;
    FRotator InitialView=FRotator::ZeroRotator;
    FVector Start=FVector::ZeroVector;
    double Approach=0, LetGo=-1, Weight=0, Focus=0, Latch=0, Push=0;
    double StartAngle=0, LastHeld=-100.;
    FVector LastStand=FVector::ZeroVector;
    void BeginAction(bool MoveCart);
    FString Operate(double Dt);
    void Follow(FVector Target,double Blend);
    FVector Stand() const;
    double Slide=0, Kick=0, ImpactSide=1;
    double Azimuth=0, Elevation=0, Side=1;
    int Damage=0;
    void Release();
    void Engage(bool Peek);
    void Transform();
    void BreakFree();
    void Animate(double Dt);
    bool InReach() const;
    void Rattle(FName Name,float Level,float Pitch=1.f) const;
};
