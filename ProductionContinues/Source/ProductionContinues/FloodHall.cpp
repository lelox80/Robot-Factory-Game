#include "FloodHall.h"
#include "FactoryGame.h"
#include "LabSurface.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
// Distances from the west wall of the service wing. The panel is on the -Y side.
FVector P(double X,double Y,double Z) { return {FFloodHall::StartX+500.-X,FFloodHall::CenterY+Y,Z}; }
constexpr auto Wall=TEXT("/Game/Kits/ServiceAccess/Wall600");
constexpr auto Slab=TEXT("/Game/Kits/ServiceAccess/Slab600");
constexpr auto Lamp=TEXT("/Game/Factory/M_Filament");
constexpr auto Marker=TEXT("/Game/Factory/M_Status");
const FLinearColor Iron(.103f,.136f,.138f), Black(.012f,.022f,.023f), Rust(.31f,.095f,.035f);
const FLinearColor Teal(.065f,.235f,.225f), Steel(.32f,.38f,.34f), Ochre(.93f,.42f,.055f);
const FLinearColor Blue(.26f,.63f,.83f), Aqua(.53f,.71f,.34f), Amber(1.f,.48f,.16f);

void Light(FFactoryGame& Game,FVector At,FLinearColor Tint,float Range,float Power)
{
    auto* A=Game.World->SpawnActor<APointLight>(At,FRotator::ZeroRotator);
    A->Tags.Add("WorkshopSystemFixture");
    auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->bUseInverseSquaredFalloff=false;
    L->SetAttenuationRadius(Range);
    L->SetIntensity(Power);
    L->SetLightColor(Tint);
}

// Structural collision is independent of cladding ribs, painted seams and pipe flanges.
void Solid(FFactoryGame& Game,FVector At,FVector Size)
{
    auto* A=Lab::Box(Game,At,Size,{},nullptr,true);
    A->Tags.Add("NoTraversal");
    A->SetActorHiddenInGame(true);
}

void Deck(FFactoryGame& Game,double A,double B,double Z,bool Ceiling)
{
    const double Width=(B-A)/600.;
    for (double Y:{-240.,240.})
        Lab::Mesh(Game,Slab,P((A+B)*.5,Y,Z+(Ceiling?26.:-1.)),{},{Width,.8,1});
}

// Broad circular intake with a bolted return flange, deep blades and a bar screen.
void Intake(FFactoryGame& Game,FVector At,double Scale)
{
    FLabParts F;
    F.Init(Game,At,{});
    F.Disc({0,0,0},125*Scale,19,Iron);
    F.Disc({9,0,0},118*Scale,8,Rust);
    F.Disc({13,0,0},103*Scale,3,Black);
    for (int I=0;I<16;++I)
    {
        const double A=I*UE_DOUBLE_PI/8.;
        const FVector D(0,FMath::Cos(A)*Scale,FMath::Sin(A)*Scale);
        F.Disc(D*111+FVector(15,0,0),3.7*Scale,5,Steel);
        if (!(I%2)) F.Box(D*58+FVector(17,0,0),{4,76*Scale,22*Scale},Iron,{0,0,-I*22.5+17.});
    }
    F.Disc({18,0,0},28*Scale,8,Teal);
    F.Disc({22,0,0},15*Scale,3,Rust);
    for (int I=-6;I<=6;++I)
    {
        const double Half=FMath::Sqrt(104.*104.-I*I*225.)*Scale;
        F.Box({26,I*15.*Scale,0},{6,4.7*Scale,Half*2},Iron);
    }
    for (double S:{-1.,1.}) F.Box({30,0,S*39*Scale},{4,202*Scale,5*Scale},Steel);
    Solid(Game,At+FVector(15,0,0),{34,208*Scale,208*Scale});
}

void Landing(FFactoryGame& Game,bool Exit)
{
    const double Start=Exit?3250:0, End=Exit?4500:1100;
    const double Edge=Exit?4000:500;
    const double Mid=Exit?3625:800;
    const double S=Exit?-1.:1.;
    Solid(Game,P(Exit?4250:250,0,-310),{500,960,620});
    Deck(Game,Exit?4000:0,Exit?4500:500,0,false);
    Deck(Game,Start,Mid,550,true);
    Deck(Game,Mid,End,550,true);
    Lab::Mesh(Game,Wall,P(Edge-S*6,0,-610),{},{.4,1.6,610./600.});
    FLabParts F;
    F.Init(Game,P(Edge,0,0),{});
    // Chipped nosing and two recessed rung runs mark the way out in either direction.
    F.Box({S*10,0,-6},{22,960,12},Iron);
    F.Box({S*19,0,1.6},{8,952,1.8},Ochre);
    for (double Side:{-1.,1.})
    {
        for (int I=0;I<11;++I)
            F.Box({S*7,Side*(43.+38*I),1.2},{15,18,1.7},Ochre,{0,32,0});
        for (double Y:{180.,244.}) F.Box({-S*10,Side*Y,-141},{8,6,282},Iron);
        for (int J=0;J<10;++J)
            F.Rod({-S*15,Side*178,-14.-29*J},{-S*15,Side*246,-14.-29*J},3,J%3?Steel:Ochre);
        F.Glow({-S*11,Side*127,-28},{5,44,6},Marker);
        Lab::Mesh(Game,TEXT("/Game/Kits/ServiceAccess/Manifold600"),P((Start+End)*.5,Side*320,417),
            {},{(End-Start)/600.,1,.58});
    }
    for (double X:{Start+180,End-180})
        Lab::Mesh(Game,TEXT("/Game/Kits/Sandbox/RoofTruss"),P(X,0,512),{0,90,0},{1.6,1,1});
    // Keep headroom all the way to the back wall on the dry landing.
    Intake(Game,P(End-5,0,Exit?380:217),1.18);
    // Asymmetrical return headers, with crusted flanges close to the tide mark.
    for (int I=0;I<3;++I)
    {
        const double Y=I==0?-344.:I==1?300.:395.;
        const double R=I==0?47.:33.;
        const double X=End-76;
        FLabParts Pipe;
        Pipe.Init(Game,P(X,Y,0),{});
        Pipe.Rod({0,0,-599},{0,0,550},R,I==1?Rust:Teal);
        for (double Z:{-405.,-94.,34.,313.,441.})
        {
            Pipe.Rod({0,0,Z-8},{0,0,Z+8},R+9,Iron);
            Pipe.Rod({0,0,Z-2},{0,0,Z+2},R+10,Rust);
        }
        Solid(Game,P(X,Y,-25),{R*1.7,R*1.7,1150});
    }
    Light(Game,P(Edge-S*210,0,226),Blue,610,6.8f);
    Light(Game,P(Edge+S*96,0,-98),Aqua,430,5.1f);
}

// A single solid lintel and two cheeks leave the entire stated bore swimmable.
void Sluice(FFactoryGame& Game,double A,double B,double Left,double Right,double Top)
{
    const double Width=Right-Left, Y=(Left+Right)*.5, X=(A+B)*.5;
    Solid(Game,P(X,0,(550+Top)*.5),{B-A,960,550-Top});
    Solid(Game,P(X,(Left-480)*.5,(Top-610)*.5),{B-A,480+Left,610+Top});
    Solid(Game,P(X,(Right+480)*.5,(Top-610)*.5),{B-A,480-Right,610+Top});
    Lab::Mesh(Game,Slab,P(X,Y,Top+26),{},{(B-A)/600.,Width/600.,1});
    for (double Side:{-1.,1.})
    {
        const double Edge=Y+Side*Width*.5;
        Lab::Mesh(Game,Wall,P(X,Edge+Side*3,-610),{0,90,0},{.2,(B-A)/600.,(610+Top)/600.});
        FLabParts Run;
        Run.Init(Game,P(X,Edge,-450),{});
        Run.Box({0,-Side*5,0},{B-A,5,24},Teal);
        Run.Box({0,-Side*8,6},{B-A,2,4},Ochre);
        for (int I=-1;I<=1;++I)
        {
            Run.Box({I*(B-A)*.35,-Side*6,-37},{62,9,16},Iron);
            Run.Glow({I*(B-A)*.35,-Side*12,-37},{45,4,5},Marker);
        }
    }
    for (double Face:{A,B})
    {
        const double S=Face==A?1.:-1.;
        const double D=Face+S*3;
        Lab::Mesh(Game,Wall,P(D,0,Top),{},{.2,1.6,(550-Top)/600.});
        Lab::Mesh(Game,Wall,P(D,(Left-480)*.5,-610),{},{.2,(480+Left)/600.,(610+Top)/600.});
        Lab::Mesh(Game,Wall,P(D,(Right+480)*.5,-610),{},{.2,(480-Right)/600.,(610+Top)/600.});
        FLabParts F;
        F.Init(Game,P(Face,Y,Top),{});
        F.Box({S*7,0,17},{11,Width+64,34},Iron);
        F.Box({S*13,0,6},{3,Width+64,7},Ochre);
        for (double Side:{-1.,1.})
        {
            F.Box({S*8,Side*(Width/2+14),-(610+Top)/2},{12,28,610+Top},Iron);
            for (int I=0;I<6;++I)
                F.Box({S*15,Side*(Width/2+14),-34.-I*45},{3,24,12},Ochre);
            F.Glow({S*16,Side*(Width/2+14),-12},{5,16,16},Marker);
        }
        Light(Game,P(Face-S*90,Y,-368),Aqua,369,5.7f);
    }
    Light(Game,P(X,Y,-485),Aqua,407,3.2f);
}

void Refuge(FFactoryGame& Game)
{
    Solid(Game,P(2065,0,268),{730,960,36});
    Deck(Game,1700,2430,250,true);
    Lab::Mesh(Game,TEXT("/Game/Kits/ServiceAccess/Manifold600"),P(2065,340,143),{},
        {730./600.,1,.47});
    // The pressure gauge and its feed line sit on the downstream bulkhead.
    FLabParts Gauge;
    Gauge.Init(Game,P(2423,-270,84),{});
    Gauge.Rod({10,0,-638},{10,0,0},11,Rust);
    Gauge.Disc({10,0,0},59,26,Iron);
    Gauge.Disc({23,0,0},52,4,Ochre);
    Gauge.Disc({25,0,0},47,3,Steel);
    for (int I=-6;I<=6;++I)
    {
        const double A=I*UE_DOUBLE_PI/9.;
        Gauge.Box({28,37.*FMath::Sin(A),37.*FMath::Cos(A)},{3,3,9},I>3?Rust:Black,{0,0,I*20.});
    }
    Gauge.Rod({30,-4,-7},{30,21,30},2.3,Rust);
    Gauge.Disc({31,0,0},6,4,Black);
    for (double Side:{-1.,1.})
    {
        Gauge.Rod({15,Side*76,-429},{15,Side*76,165},5,Iron);
        for (int I=0;I<8;++I)
            Gauge.Box({20,Side*76,-404.+46*I},{8,14,20},Ochre);
    }
    Light(Game,P(2215,-305,98),Amber,405,5.3f);
    Light(Game,P(2010,-90,-195),Amber,374,4.2f);
}

// Translucent ripples let the shaft stay visible from below.
// The three bays all share these meshes. Tick only moves their transforms.
enum class EWaterPart { Film, Reflection, Drip };
UStaticMesh* WaterMesh(FFactoryGame& Game,EWaterPart Part)
{
    const bool Trail=Part==EWaterPart::Reflection;
    auto* Result=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    FMeshDescription Mesh;
    FStaticMeshAttributes Attr(Mesh);
    Attr.Register();
    auto UVs=Attr.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    auto Positions=Attr.GetVertexPositions();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    const auto Group=Mesh.CreatePolygonGroup();
    const FName Slot(TEXT("Current"));
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    auto* Finish=Game.Asset<UMaterialInterface>(Part==EWaterPart::Film?TEXT("/Game/Lens/M_PumpWater"):
        TEXT("/Game/Arrival/Works/M_Spatter"));
    Result->GetStaticMaterials().Emplace_GetRef(Finish,Slot).UVChannelData=FMeshUVChannelInfo(120.f);
    auto Ripple=[&](FVector Mid,FVector U,FVector V)
    {
        FVertexInstanceID Corner[4];
        int Index=0;
        for (FVector Point:{Mid-U-V,Mid-U+V,Mid+U+V,Mid+U-V})
        {
            const auto Node=Mesh.CreateVertex();
            Positions[Node]=FVector3f(Point);
            const auto I=Mesh.CreateVertexInstance(Node);
            Corner[Index++]=I;
            Normals[I]=FVector3f(0,0,1);
            Tangents[I]=FVector3f(1,0,0);
            Signs[I]=1.f;
            UVs.Set(I,0,FVector2f(Point.X/120.,Point.Y/120.));
        }
        FVertexInstanceID First[]={Corner[0],Corner[1],Corner[2]};
        FVertexInstanceID Last[]={Corner[0],Corner[2],Corner[3]};
        Mesh.CreateTriangle(Group,First);
        Mesh.CreateTriangle(Group,Last);
    };
    // The thin sheet slides a few centimetres within the side walls. Short,
    // staggered crests break the specular streak into low-resolution facets.
    if (Part==EWaterPart::Film) Ripple({0,0,0},{308,0,0},{0,492,0});
    if (Part==EWaterPart::Drip)
    {
        for (double Radius:{29.,45.,67.})
        {
            for (int I=0;I<32;++I)
            {
                if ((I+int(Radius))%7==0) continue;
                const double A=I*UE_DOUBLE_PI/16.;
                const FVector U(FMath::Cos(A),FMath::Sin(A),0);
                Ripple(U*Radius,U*1.2,FVector(-U.Y,U.X,0)*(.098*Radius));
            }
        }
    }
    FRandomStream Noise(Trail?491:531);
    const int Count=Part==EWaterPart::Drip?0:Trail?30:0;
    for (int I=0;I<Count;++I)
    {
        const double X=Noise.FRandRange(-1,1);
        const double Y=Noise.FRandRange(-1,1);
        const double Half=Noise.FRandRange(5,35);
        const double Tilt=FMath::Sin(X*10+Y*4);
        const FVector At(X*(Trail?92.:289.),Y*(Trail?43.:455.),Noise.FRandRange(.1f,.72f));
        Ripple(At,{Noise.FRandRange(.5f,1.8f),0,0},{Tilt*Half*.14,Half,.08});
    }
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bMarkPackageDirty=false;
    Params.bCommitMeshDescription=false;
    return Result->BuildFromMeshDescriptions({&Mesh},Params)?Result:nullptr;
}
}

void FFloodHall::Setup(FFactoryGame& Game)
{
    G=&Game;
    // The original wing provides the fourth wall and the opening at X=0.
    Solid(Game,P(2250,0,568),{4500,960,36});
    Solid(Game,P(2250,0,-628),{3500,960,36});
    Solid(Game,P(4516,0,-30),{32,960,1160});
    Lab::Mesh(Game,Wall,P(4506,0,0),{},{.4,1.6,550./600.});
    for (double Side:{-1.,1.})
    {
        Solid(Game,P(2250,Side*(HalfWidth+16),-30),{4500,32,1160});
        for (int I=0;I<8;++I)
        {
            const double X=(I+.5)*562.5;
            for (double Z:{-610.,-30.})
                Lab::Mesh(Game,Wall,P(X,Side*(HalfWidth+2.25),Z),{0,90,0},{.15,.9375,580./600.});
        }
    }
    for (int I=0;I<6;++I)
        Deck(Game,500.+3500.*I/6,500.+3500.*(I+1)/6,-610,false);
    Landing(Game,false);
    Landing(Game,true);
    Sluice(Game,1100,1700,-185,185,-265);
    Sluice(Game,2430,3250,20,360,-240);
    Refuge(Game);

    // Suspended service lights repeat at each place where the player can breathe.
    // Only the middle shaft has power from the warm emergency circuit.
    auto* Sheet=FApp::CanEverRender()?WaterMesh(Game,EWaterPart::Film):nullptr;
    auto* Trail=FApp::CanEverRender()?WaterMesh(Game,EWaterPart::Reflection):nullptr;
    auto* Rings=FApp::CanEverRender()?WaterMesh(Game,EWaterPart::Drip):nullptr;
    for (double X:{800.,2065.,3625.})
    {
        const bool Warm=X==2065;
        const double Length=X==800?600.:Warm?730.:750.;
        const double Height=Warm?176.:356.;
        FLabParts F;
        F.Init(Game,P(X,0,Height),{});
        for (double Y:{-81.,81.})
            F.Rod({0,Y,0},{0,Y,(Warm?250.:550.)-Height},2,Iron);
        F.Box({0,0,6},{47,204,14},Iron);
        F.Box({0,0,1},{44,198,7},Steel);
        for (double S:{-1.,1.})
            F.Glow({S*10,0,-3},{9,182,6},Warm?Lamp:Marker);
        for (int I=-4;I<=4;++I)
            F.Box({0,22.*I,-7},{43,2,2},Black);
        Light(Game,P(X,0,Height-57),Warm?Amber:Blue,Warm?494:682,Warm?7.2f:10.1f);
        // Darkened lower steel and an irregular mineral deposit at the high-water mark.
        const FVector Centre=P(X,0,WaterZ);
        FLabParts Line;
        Line.Init(Game,Centre,{});
        FRandomStream Salt(int32(X)+41);
        for (double Side:{-1.,1.})
        {
            Line.Box({0,Side*478,-6},{Length,5,21},Black);
            Line.Box({Side*(Length*.5-2),0,-6},{5,960,21},Black);
            for (int I=0;I<24;++I)
            {
                const double H=Salt.FRandRange(3,10);
                Line.Box({Length*((I+.5)/24.-.5),Side*475,6-H*.5},{Length/24.,2,H},I%5?FLinearColor(.159f,.124f,.043f):Rust);
            }
        }
        if (!Sheet || !Trail || !Rings) continue;
        auto Surface=[&](UStaticMesh* Mesh)
        {
            auto* A=Lab::Mesh(Game,TEXT("/Engine/BasicShapes/Cube"),Centre,{});
            A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            return A;
        };
        auto* Film=Surface(Sheet);
        Film->SetActorScale3D({Length/600.,1,1});
        auto* Drips=Surface(Rings);
        Drips->SetActorLocation(Centre+FVector(86,322,1));
        Pools.Add(FPool{Centre,Length,Film,Surface(Trail),Drips});
    }
}

void FFloodHall::Tick(double Time,bool Under)
{
    for (const FPool& Pool:Pools)
    {
        const FVector Eye=G->Eye-Pool.Centre;
        if (Eye.SizeSquared()>FMath::Square(1650.)) continue;
        const double Phase=Time*.32+Pool.Length;
        Pool.Surface->SetActorLocation(Pool.Centre+FVector(1.1*FMath::Sin(Phase),1.5*FMath::Cos(.73*Phase),0));
        const double Radius=.05+.95*Factory::Wrap(Time*.24+Pool.Length*.01,1.);
        Pool.Rings->SetActorScale3D({Radius,Radius,1});
        // Intersect the eye-to-mirrored-lamp ray with the surface. Viewed from
        // below, the highlight follows the submerged guide lamps instead.
        const double Depth=Under?318.:Pool.Length==730?226.:406.;
        const FVector Hit=Eye*(Depth/(Depth+FMath::Abs(Eye.Z)));
        const double X=FMath::Clamp(Hit.X,103.-Pool.Length*.5,Pool.Length*.5-103.);
        const double Y=FMath::Clamp(Hit.Y,-385.,385.);
        Pool.Reflection->SetActorLocation(Pool.Centre+FVector(X,Y+2*FMath::Sin(Phase),Under?-1.4:1.));
        Pool.Reflection->SetActorScale3D({.68+.04*FMath::Cos(Phase),.66+.03*FMath::Sin(Phase*1.9),1});
    }
}
