#pragma once
#include "LabSurface.h"

class ACameraActor;
class SWidget;

struct FSecurityDoor
{
    bool Setup(FFactoryGame& Game);
    void Reset();
    void Shutdown();
    void Jump(bool Barricaded=false);
    FString Tick(double Dt,bool Allow);
    bool Busy() const { return Grabbing || Peeking(); }
    bool Peeking() const { return Looking; }
    bool Blocks() const { return G && !Broken() && FMath::Abs(Angle)<68.; }
    bool Barred() const { return Braced; }
    bool Broken() const { return Ruined; }
    int Blows() const { return Damage; }
    bool Intersects(FVector2D From,FVector2D To,double Radius=0.) const;
    bool Strike(FVector2D From);
    void OpenForPatrol(FVector2D From);
    FVector Center() const { return Origin; }
#if !UE_BUILD_SHIPPING
    void Test(int Step);
    double MouseSample=0.;
#endif
private:
    FFactoryGame* G=nullptr;
    FVector Origin{-500,2010,0};
    AStaticMeshActor *Leaf=nullptr, *Cart=nullptr, *Cabinet=nullptr;
    ACameraActor* Scope=nullptr;
    FLabParts Frame, Skin, Lever, Rails, Tear[4];
    TSharedPtr<SWidget> Mask;
    bool Grabbing=false, Looking=false, Dragged=false, Braced=false, Ruined=false;
    double Angle=0, Goal=0, Swing=1, Hold=0, Grip=0, Travel=0;
    double Slide=0, Destination=0, Kick=0, ImpactSide=1;
    double Azimuth=0, Elevation=0, Side=1;
    int Damage=0;
    void Release();
    void Engage(bool Peek);
    void Transform();
    void BreakFree();
    void Animate(double Dt);
    void Drag(double Delta);
    bool InReach() const;
    void Rattle(FName Name,float Level,float Pitch=1.f) const;
};
