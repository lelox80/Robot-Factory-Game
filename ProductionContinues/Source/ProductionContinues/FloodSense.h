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
    void Tick(double Dt,const FWorkshopSwim& Swim,bool Sight,double Black,bool LampOn);
    void Reset();
    void Shutdown();
    int Pings=0,Replies=0;
    bool Lit=false;
    double Impact=0.,Tunnel=0.,Runoff=0.,LastBreath=0.;
    int Beats=0,Inhales=0,Strokes=0,Clutches=0,Loaded=0,Played=0;
    bool HasWaterLens() const { return bool(WaterLens.Get()); }
    bool HasVision() const { return VisionActive; }
private:
    FFactoryGame* G=nullptr;
    TSharedPtr<SSubmersion> Overlay;
    TStrongObjectPtr<class UMaterialInstanceDynamic> WaterLens,Vision;
    bool VisionActive=false,HitWater=false,WasClimbing=false;
    double Submersion=0.,NextBeat=0.,NextStroke=0.,NextBreath=0.,Thump=0.,Rinse=0.;
    TWeakObjectPtr<class UAudioComponent> Bed,Breathing,SplashTrack;
    TArray<TWeakObjectPtr<class UAudioComponent>> Tails;
    void LoadKit();
    void StopKit();
    void Events(double Dt,const FWorkshopSwim& Swim);
    UAudioComponent* Cue(FName Key,float Level,float Pitch=1.f);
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
