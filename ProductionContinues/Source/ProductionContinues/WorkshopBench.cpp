#include "ServiceLab.h"
#include "FactoryGame.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"

namespace
{
const FLinearColor Steel(.085f,.096f,.078f), Rubber(.016f,.020f,.017f), Ochre(.54f,.29f,.062f);
const TCHAR* WarmLight=TEXT("/Game/Factory/M_Filament");
void Lamp(FFactoryGame& G,FVector At,FLinearColor Color,float Radius,float Power)
{
    auto* A=G.World->SpawnActor<APointLight>(At,FRotator::ZeroRotator);
    A->Tags.Add("WorkshopSystemFixture");
    auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->bUseInverseSquaredFalloff=false;
    L->SetAttenuationRadius(Radius);
    L->SetLightColor(Color);
    L->SetIntensity(Power);
}

}

void FServiceLab::Setup(FFactoryGame& Game,FRobot& Guard)
{
    G=&Game;
    const FRotator Facing(0,-90,0);
    auto Plate=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=false)
    {
        auto* A=Lab::Box(*G,At,Size,{},nullptr,Solid);
        Lab::Tint(A,Color);
        return A;
    };
    // Service consoles face the aisle. Wiring runs behind the cabinets and into the robot dock.
    for (int I=0;I<4;++I)
    {
        const double X=-18.+116.*I;
        Install(Game,I,FTransform(Facing,FVector(X,2078,0)));
        Plate({X,2050,224},{6,6,62},Rubber);
        Plate({X,2160,.6},{81,5,.9},Ochre);
    }
    for (int K=0;K<3;++K)
    {
        const double Z=239.+K*8.;
        Plate({331,2051,Z},{719,5,5},K==1?Ochre:Rubber);
        Plate({680.+K*8.,2051,Z/2},{5,5,Z},K==1?Ochre:Rubber);
    }
    // The crawler retracts a real shutter over a collectible supply. Its collision
    // follows the door so the usual reach and occlusion checks apply to the pickup.
    Plate({444,2031,102},{80,16,203},Steel,true);
    Plate({444,2059,49},{80,43,98},Steel,true);
    Plate({444,2059,185},{81,43,34},Rubber,true);
    for (double Side:{-1.,1.}) Plate({444+Side*38.,2059,133},{6,45,73},Steel,true);
    Plate({444,2060,99},{72,42,3},Ochre,true);
    Supply=Lab::Mesh(*G,TEXT("/Game/Kits/Field/FirstAid"),{444,2058,118},Facing);
    Lamp(*G,{444,2076,149},{.96f,.72f,.42f},102,2.1f);
    Shutter=Plate({444,2084,134},{73,6,70},Rubber,true);
    for (int I=0;I<7;++I)
    {
        auto* Slat=Plate({444,2088,104.+I*10.},{71,2,8},I==0?Ochre:Steel);
        Slat->AttachToActor(Shutter,FAttachmentTransformRules::KeepWorldTransform);
    }
    Plate({444,2083,64},{10,4,34},Ochre);
    Plate({444,2083,64},{34,4,10},Ochre);
    // A low feeder duct in the gap between the vault rail and the east wall.
    const double Track=688.;
    for (double S:{-1.,1.})
    {
        Plate({Track+S*60,2327,32},{9,273,64},Steel,true);
        Plate({Track+S*45,2327,.7},{6,292,1},Ochre);
        for (int I=0;I<5;++I)
        {
            const double Y=2200.+I*61.;
            Plate({Track+S*54,Y,31},{4,7,62},Rubber);
            Lab::Box(*G,{Track+S*51,Y,35},{2,9,7},{},WarmLight);
        }
    }
    Plate({Track,2327,67},{129,273,8},Steel,true);
    for (int I=0;I<9;++I) Plate({Track-56.+I*14,2189,67},{8,4,7},Ochre);
    Lamp(Game,{117,2185,259},{.77f,.93f,1},391,2.4f);
    Lamp(Game,{335,2144,214},{1,.63f,.25f},311,1.8f);
    Lamp(Game,{Track,2418,48},{1,.66f,.28f},224,3.f);
    Remote.Setup(Game,{Track,2110,14},{Track,2464,37},&Guard);
    const FVector Origin(356,2100,324);
    Watch.Setup(Game,Origin,(FVector(137,2240,131)-Origin).Rotation());
    const FVector East(786,2500,303);
    DockWatch.Setup(Game,East,(FVector(472,2190,81)-East).Rotation());
    Reset();
}
