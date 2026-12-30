#include "ServiceDuct.h"
#include "FactoryGame.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"

namespace
{
const FLinearColor Iron(.117f,.144f,.137f),Dark(.027f,.035f,.033f),Zinc(.37f,.405f,.36f);
const FLinearColor Amber(.95f,.415f,.055f),Bakelite(.47f,.085f,.025f),Enamel(.18f,.255f,.228f);
const TCHAR* Lens=TEXT("/Game/Factory/M_Filament");
void Lamp(FFactoryGame& Game,FVector At,float Radius,float Power)
{
    auto* A=Game.World->SpawnActor<APointLight>(At,FRotator::ZeroRotator);
    A->Tags.Add("WorkshopSystemFixture");
    auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->bUseInverseSquaredFalloff=false;
    L->SetAttenuationRadius(Radius);
    L->SetLightColor({1.f,.72f,.41f});
    L->SetIntensity(Power);
}

AStaticMeshActor* Plate(FFactoryGame& Game,FVector At,FVector Size,FLinearColor Color,FRotator Tilt={})
{
    auto* A=Lab::Box(Game,At,Size,Tilt,nullptr,true);
    Lab::Tint(A,Color);
    A->Tags.Add("NoTraversal");
    return A;
}
}

void FServiceDuct::BuildTools()
{
    const FVector Origin=ToolAt-FVector(0,0,96);
    Plate(*G,Origin+FVector(0,0,89),{135,55,7},Iron);
    FLabParts Bench;
    Bench.Init(*G,Origin,{});
    Bench.Box({0,0,93},{57,31,1},Dark);
    for(double S:{-1.,1.})
    {
        Plate(*G,Origin+FVector(S*60,0,43),{8,48,86},Enamel);
        Bench.Box({S*60,0,4},{10,51,8},Dark);
        Bench.Box({S*30,0,93},{2,30,1},Amber);
        Bench.Box({0,S*15,93},{60,2,1.1},Amber);
        Bench.Box({S*59,-27.5,89},{10,1,6},Amber);
        Bench.Box({S*60,29,123},{5,5,71},Dark);
    }
    Bench.Box({0,27,42},{116,4,36},Iron);
    Bench.Box({0,20,157},{129,19,6},Iron);
    Bench.Glow({0,18,153},{93,7,2},Lens);
    Lamp(*G,Origin+FVector(0,4,143),115,3.8f);

    // Flat blade at the origin. Its axis remains aligned with the screw during a turn.
    Driver.Init(*G,ToolAt,{});
    Driver.Box({-1.6,0,0},{3.2,1.6,.38},Zinc);
    Driver.Disc({-10,0,0},.58,15,Zinc);
    Driver.Disc({-18,0,0},2.45,2,Dark);
    Driver.Disc({-25,0,0},2.45,13,Amber);
    for(int I=0;I<6;++I)
    {
        const double Angle=I*UE_DOUBLE_PI/3.;
        Driver.Box({-25,2.42*cos(Angle),2.42*sin(Angle)},{8,.52,.52},Bakelite);
    }
    Driver.Disc({-32,0,0},2.,1.5,Dark);
    for(int I=0;I<3;++I)
    {
        const double X=41.+6*I;
        Bench.Disc({X,7,94},2,3,Zinc,{90,0,0});
        Bench.Disc({X,7,95.6},1,.2,Dark,{90,0,0});
    }
}

FVector FServiceDuct::FGrate::Screw(int Index) const
{
    return Center+FVector(Index%2?66.:-66.,0,Index<2?-37.:37.);
}

void FServiceDuct::BuildGrate(FGrate& Port)
{
    const FVector At=Port.Center;
    Port.Blocker=Plate(*G,At,{150,9,110},Dark);
    Port.Blocker->SetActorHiddenInGame(true);
    Port.Shutter.Init(*G,At,{});
    auto& Face=Port.Shutter;
    Face.Box({0,0,0},{5,6,101},Dark);
    for(double S:{-1.,1.})
    {
        Face.Box({73*S,0,0},{13,11,110},Iron);
        Face.Box({64*S,0,0},{11,10,110},Enamel);
        Face.Box({0,0,51*S},{130,10,8},Enamel);
        Face.Box({0,-5,51*S},{77,1.1,2.5},Amber);
        Face.Box({0,5,51*S},{77,1.1,2.5},Amber);
        Face.Box({66*S,-5,0},{4,3,33},Dark);
        Face.Box({66*S,-9,0},{3,3,33},Zinc);
        for(double K:{-1.,1.}) Face.Box({66*S,-7,15*K},{4,7,4},Zinc);
    }
    for(int I=-5;I<=5;++I)
    {
        const double Z=8.5*I;
        Face.Box({0,0,Z},{119,9,2.5},Iron,{0,0,34});
        Face.Box({0,-3.9,Z+2.55},{119,1,1.35},Zinc);
    }
    for(int I=0;I<4;++I)
    {
        auto& Bolt=Port.Bolts[I];
        Bolt.Init(*G,Port.Screw(I),{});
        const FVector P=Port.Screw(I)-At;
        for(double S:{-1.,1.})
        {
            Face.Disc(P+FVector(0,5.55*S,0),5.5,.9,Dark,{0,90,0});
            Bolt.Disc({0,6.6*S,0},4.4,1.4,Amber,{0,90,0});
            Bolt.Box({0,7.4*S,0},{6,.4,1.1},Dark);
        }
    }
}

void FServiceDuct::Setup(FFactoryGame& Game)
{
    G=&Game;
    Ports[0].Center={-1850,3782,255};
    Ports[1].Center={-3000,3782,55};
    BuildTools();
    FLabParts Trim;
    Trim.Init(Game,{},{});
    // Sheet-metal partition. The two 150 x 110 clear openings are real cutouts.
    auto Wall=[&](double X1,double X2,double Bottom,double Top)
    {
        Plate(Game,{(X1+X2)/2,3800,(Bottom+Top)/2},{X2-X1,20,Top-Bottom},Iron);
    };
    Wall(-3320,-3075,0,565);
    Wall(-2925,-1925,0,565);
    Wall(-1775,-1550,0,565);
    for(int I=0;I<2;++I)
    {
        auto& Port=Ports[I];
        const double X=Port.Center.X,Floor=Port.Center.Z-55;
        const double Side=I?1.:-1.;
        Wall(X-75,X+75,Floor+110,565);
        if(Floor>0)
        {
            Wall(X-75,X+75,0,Floor);
            Trim.Box({X,3788,194},{141,3,10},Amber);
            for(int K=-4;K<=4;++K) Trim.Box({X+14.*K,3785,194},{6,2,11},Dark,{29,0,0});
        }
        BuildGrate(Port);
        Trim.Box({X+87*Side,3784,Floor+117},{341,10,9},Dark);
        Trim.Box({X+87*Side,3778,Floor+117},{341,2,3},Zinc);
        for(double S:{-1.,1.})
        {
            Trim.Box({X+84*S,3789,Floor+55},{16,2,110},Dark);
            Trim.Box({X+88*S,3787,Floor+55},{4,3,110},Zinc);
            Trim.Box({X+110*S,3786,282},{7,8,563},Enamel);
        }
        // Both elbows have horizontal landings. The duct turns towards the other landing.
        Plate(Game,{X,4017.5,Floor+115},{150,415,10},Enamel);
        if(Floor>0) Plate(Game,{X,4017.5,Floor-5},{150,415,10},Enamel);
        Plate(Game,{X-80*Side,4017.5,Floor+55},{10,415,120},Iron);
        Plate(Game,{X+80*Side,3942.5,Floor+55},{10,265,120},Iron);
        Plate(Game,{X,4230,Floor+55},{150,10,120},Iron);
        for(int K=0;K<4;++K)
        {
            const double Y=3825+95.*K;
            Trim.Box({X,Y,Floor+108},{150,6,4},Dark);
            Trim.Box({X,Y,Floor+1},{150,5,2},Zinc);
            for(double S:{-1.,1.})
                if(K<3 || S!=Side) Trim.Box({X+73*S,Y,Floor+55},{4,5,110},Dark);
        }
        for(double S:{-1.,1.})
        {
            Trim.Box({X+52*S,4018,Floor+.5},{4,413,1},Amber);
            for(int K=0;K<3;++K)
                Trim.Box({X+Side*(K-1)*21,4223,Floor+50+S*9},{8,3,27},Amber,
                         FRotator(38*S*Side,0,0));
        }
        Trim.Box({X,4218,Floor+91},{73,12,12},Dark);
        Trim.Glow({X,4211,Floor+91},{62,3,5},Lens);
        Lamp(Game,{X,4160,Floor+72},277,3.5f);
        Lamp(Game,{X,3880,Floor+78},210,2.f);
    }
    // A continuous incline. Offset the two solids along the panel normal to keep
    // both walking surfaces flush at the joint with each level landing.
    const FRotator Slope(FMath::RadiansToDegrees(atan(.2)),0,0);
    const double Length=FMath::Sqrt(1000.*1000.+200.*200.);
    const FVector Mid(-2425,4150,100);
    auto Local=[&](double X,double Y,double Z){return Mid+Slope.RotateVector({X,Y,Z});};
    Plate(Game,Local(0,0,-5),{Length,150,10},Enamel,Slope);
    Plate(Game,Local(0,0,115),{Length,150,10},Enamel,Slope);
    for(double S:{-1.,1.})
    {
        Plate(Game,Local(0,80*S,55),{Length+6,10,120},Iron,Slope);
        Trim.Box(Local(0,53*S,.4),{Length,3,.8},Amber,Slope);
    }
    for(int K=-5;K<=5;++K)
    {
        const double X=K*96.;
        for(double S:{-1.,1.})
        {
            Trim.Box(Local(X,S*73,53),{5,4,110},Dark,Slope);
            for(int J=0;J<4;++J)
                Trim.Box(Local(X,S*70.8,11+25.*J),{2.8,1,3},Zinc,Slope);
        }
        Trim.Box(Local(X,0,107),{6,150,5},Dark,Slope);
        Trim.Box(Local(X,0,.4),{3,150,.9},Dark,Slope);
        if(K%4==0)
        {
            Trim.Glow(Local(X,0,103),{5,61,3},Lens,Slope);
            Lamp(Game,Local(X,0,79),318,3.2f);
        }
    }
    for(int K=0;K<3;++K)
    {
        Trim.Box({-2435,3785,364+K*13.},{1750,9,9},K==2?Bakelite:Dark);
        for(int J=0;J<9;++J)
            Trim.Box({-3235+J*200.,3780,364+K*13.},{8,8,13},Zinc);
    }
    Reset();
}
