#pragma once
#include "CoreMinimal.h"
#include "LabSurface.h"

class FFactoryGame;
struct FWorkshopSwim;
class SSubmersion;
class APointLight;
class USoundWaveProcedural;

struct FFloodSense
{
    void Setup(FFactoryGame& Game);
    void Tick(double Dt,const FWorkshopSwim& Swim,bool Sight,double Black);
    void Reset();
    void Shutdown();
    int Pings=0,Replies=0;
    bool Lit=false;
private:
    FFactoryGame* G=nullptr;
    TSharedPtr<SSubmersion> Overlay;
    TWeakObjectPtr<class UMaterialInterface> WaterLens;
    TWeakObjectPtr<APointLight> ReturnLight,MachineLight;
    FLabParts Head;
    double PulseAge=10.,Delay=0.,ReplyAge=10.,Alarm=0.,Time=0.,Dry=0.;
    bool NearMachine=false,WasUnder=false,SeenReturn=false;
    FVector Bounce=FVector::ZeroVector;
    TWeakObjectPtr<class UAudioComponent> Speaker;
    TWeakObjectPtr<USoundWaveProcedural> Stream;
    FRandomStream Noise{4481};
    double LP=0.,Bass=0.,Wash=0.,Bubble=0.,PingSound=10.,ReplySound=10.,Clock=0.,Lift=0.;
    void Sound(double Dt,bool Under,double Effort);
    void Sonar(double Dt,const FWorkshopSwim& Swim);
};
