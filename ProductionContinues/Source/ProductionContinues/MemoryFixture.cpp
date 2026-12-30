#include "MemoryBench.h"
#include "CRTMonitor.h"
#include "FactoryGame.h"
#include "Engine/StaticMesh.h"
#include "TerminalFont.h"

namespace MemoryFinish
{
const FLinearColor Ink(.013f,.017f,.016f), Iron(.075f,.088f,.081f), Nickel(.39f,.39f,.32f);
const FLinearColor Primer(.24f,.105f,.035f), Signal(.86f,.29f,.033f), Paper(.77f,.66f,.43f);
const FLinearColor Copper(.47f,.18f,.064f);
void Block(FFactoryGame& Game,FVector At,FVector Size)
{
    auto* Hull=Lab::Box(Game,At,Size,{},nullptr,true);
    Hull->SetActorHiddenInGame(true);
    Hull->Tags.Add("NoTraversal");
}
}

void FMemoryBench::BuildUnit()
{
    using namespace MemoryFinish;
    // The exported Type A segments share the rest-pose pivot. Duplicate the geometry,
    // never the live guard, and hang the chassis forward from a service cradle.
    TArray<AStaticMeshActor*> Segments;
    AStaticMeshActor* Skull=nullptr;
    for (const auto& Entry:G->Bindings())
    {
        if (!Entry.Key.ToString().StartsWith(TEXT("A_"))) continue;
        UStaticMesh* Mesh=Entry.Value->GetStaticMeshComponent()->GetStaticMesh();
        if (!Mesh || !Mesh->GetName().StartsWith(TEXT("SM_A_"))) continue;
        auto* Part=Lab::Mesh(*G,*Mesh->GetPathName(),Head,{});
        if (Entry.Key=="A_Head") Skull=Part;
        Segments.Add(Part);
        Wreck.Add(Part);
    }
    if (!ensure(Skull)) return;
    const auto Box=[](AStaticMeshActor* A){ return A->GetStaticMeshComponent()->GetStaticMesh()->GetBoundingBox(); };
    const FBox Face=Box(Skull);
    const FQuat Tilt=FRotator(-5,0,31).Quaternion();
    const FQuat List=FRotator(-8,-9,6).Quaternion();
    const FVector Neck=Tilt.RotateVector(Face.GetCenter());
    double Floor=Neck.Z;
    for (auto* A:Segments)
        Floor=FMath::Min(Floor,Box(A).TransformBy(FTransform(Tilt)).Min.Z);
    const double Ratio=(Head.Z-10.)/FMath::Max(1.,Neck.Z-Floor);
    const FVector Size=Face.GetExtent()*Ratio;
    const FVector Center=Head-FVector(Size.X*.38,Size.Y+1.,Size.Z*.48);
    const FVector Base=Center-Neck*Ratio;
    for (auto* Part:Segments)
    {
        Part->SetActorScale3D(FVector(Ratio));
        Part->SetActorLocationAndRotation(Base,Tilt);
        if (Part==Skull)
            Part->SetActorLocationAndRotation(Center-List.RotateVector(Face.GetCenter()*Ratio),List);
        Part->GetStaticMeshComponent()->SetCastShadow(true);
    }
    UE_LOG(LogTemp,Display,TEXT("Memory recovery chassis: %d pieces, head extent %s, base %s"),
        Segments.Num(),*Size.ToString(),*Base.ToString());
    Block(*G,Head+FVector(0,-72,-66),{120,142,162});

    FLabParts Stand;
    Stand.Init(*G,{Head.X,Head.Y,0},{});
    Stand.Box({0,-85,4},{160,165,8},Iron);
    Stand.Box({0,-85,8.5},{142,153,1},Nickel);
    for (double S:{-1.,1.})
    {
        Stand.Box({63*S,-83,9.4},{6,145,1},Primer);
        Stand.Box({54*S,-94,77},{8,10,140},Iron);
        Stand.Box({54*S,-90,105},{4,3,68},Nickel);
        Stand.Box({54*S,-61,103},{6,67,7},Iron);
        Stand.Box({54*S,-30,105},{9,12,16},Primer);
        Stand.Rod({54*S,-92,54},{54*S,-33,101},2.4,Nickel);
        Stand.Rod({54*S,-92,54},{54*S,-63,77},4.,Iron);
        for (int I=0;I<5;++I)
            Stand.Box({54*S,-88,99.+7*I},{5.,2.,3.},Signal,{0,0,0});
    }
    Stand.Box({0,-94,139},{114,12,9},Iron);
    Stand.Box({0,-62,102},{80,22,7},Primer);
    // A fractured loom drapes across the missing inspection cover.
    for (int I=0;I<3;++I)
    {
        const FVector A(-15.-I*3,-23.,133.-I*2), B(-28.-I*2,-9.-I,109.-I*3);
        const FVector C(-25.-I*3,-5.-I,79.-6*I),D=C+FVector(5.-I*3,2,-9.+I);
        Stand.Rod(A,B,1.,Ink);
        Stand.Rod(B,C,.84,I==1?Primer:Ink);
        Stand.Rod(C,D,.5,Ink);
        Stand.Rod(D,D+FVector(1.-I,0,-3),.25,Copper);
    }
    FLabParts Port;
    Port.Init(*G,Head,{});
    Port.Box({0,-5,0},{13,10,5},Iron);
    Port.Box({0,0,0},{12,1,3.8},Ink);
    for (double S:{-1.,1.})
    {
        Port.Box({0,.5,1.45*S},{10.4,.65,.38},Nickel);
        Port.Rod({S*5.45,0,0},{S*5.45,.8,0},.36,Nickel);
    }
    Port.Glow({-7,.1,0},{1.6,1.1,1.25},TEXT("/Game/Factory/M_Stop"));
    Port.Box({-7,-3,0},{3,6,3},Ink);
    Latch.Init(*G,Head,{});
    Latch.Box({-6.1,1,0},{4,2.4,1.7},Signal);
    for (int I=0;I<3;++I) Latch.Box({-7.+I,2.3,0},{.4,.41,1.4},Primer);
}

void FMemoryBench::BuildCartridge()
{
    using namespace MemoryFinish;
    Cartridge.Init(*G,Head,{});
    // Origin is the rear stop. The gold edge slides all the way into both slots.
    Cartridge.Box({0,-.8,0},{8.5,11,.83},Ink);
    Cartridge.Box({0,-.5,.4},{7.9,7,.21},{.044f,.19f,.12f});
    for (int I=0;I<12;++I)
        Cartridge.Box({-3.52+I*.64,-5.24,.44},{.44,1.9,.13},{.94f,.57f,.12f});
    Cartridge.Box({0,-.49,.62},{6.96,5.4,.22},Paper);
    Cartridge.Box({-2.95,-.49,.77},{.8,5.4,.1},Signal);
    for (int I=0;I<14;++I)
        Cartridge.Box({-1.82+I*.33,.78,.79},{I%3?.14:.24,1.36,.1},Ink);
    for (double S:{-1.,1.})
        Cartridge.Box({S*.84,-2,.79},{2.25,.44,.12},Ink,{0,-S*32,0});
    Cartridge.Box({0,3.85,0},{9.,2.15,1.55},Signal);
    for (int I=0;I<5;++I)
        Cartridge.Box({-3.+I*1.5,4.94,0},{.8,.31,.8},Primer);
}

void FMemoryBench::BuildReader()
{
    using namespace MemoryFinish;
    const FRotator Facing(0,-90,0);
    CRTMonitor::Install(*G,Panel,Reader,Facing);
    if (FApp::CanEverRender()) Font.Reset(TerminalFont::Create());
    Block(*G,Reader+FVector(0,-29,-57),{83,56,180});
    FLabParts Desk;
    Desk.Init(*G,Reader,{});
    Desk.Box({0,-38,-51},{152,96,6},Iron);
    Desk.Box({0,-38,-48},{150,95,1},Nickel);
    Desk.Box({0,-18,-46.5},{66,46,2.1},Ink);
    Desk.Box({0,-18,-38.5},{57,39,14.4},Iron);
    Desk.Box({0,-18,-30.5},{64,43,2.},Ink);
    Desk.Box({0,-47,-98},{136,74,89},Iron);
    Desk.Box({0,-47,-142},{129,72,10},Ink);
    for (double S:{-1.,1.})
    {
        Desk.Box({S*34,-9,-98},{65.,3,84},S>0?Primer:Iron);
        Desk.Box({S*10,-6,-81},{9,4,3},Nickel);
        Desk.Box({S*16,1.55,-38.5},{20,1.,11},Ink);
        for (int I=0;I<5;++I)
        {
            Desk.Box({S*34,-7.2,-112.-4*I},{41,.9,1.3},Ink);
            Desk.Box({S*16,2.1,-34.5-I*2.},{19,.8,.71},Nickel);
            Desk.Box({S*27.4,6.15,-19.1-I*1.7},{5.2,.46,.91},Ink);
        }
    }
    const FVector Bay=Slot()-Reader;
    Desk.Box(Bay-FVector(0,1.62,0),{19,1.87,6.7},Ink);
    Desk.Box(Bay-FVector(0,.82,0),{17,.83,5.1},Nickel);
    Desk.Box(Bay-FVector(0,.24,0),{13,.71,3.8},Iron);
    Desk.Box(Bay,{11,.63,2.66},Ink);
    for (double S:{-1.,1.})
    {
        Desk.Box(Bay+FVector(0,.51,1.43*S),{11.7,.64,.34},Nickel);
        Desk.Box(Bay+FVector(S*7.42,-.22,0),{.72,.69,3.1},Ink);
        Desk.Box(Bay+FVector(S*7.42,.15,0),{.26,.19,2.1},Signal);
    }
    Desk.Box(PlayKey()-Reader-FVector(0,2.8,0),{14.,1.8,8.24},Ink);
    Desk.Box(PlayKey()-Reader-FVector(0,2.,0),{12.7,1.,7.53},Primer);
    Key.Init(*G,PlayKey(),{});
    Key.Box({0,-.35,0},{11.72,3.18,6.76},Signal);
    Key.Box({0,1.3,0},{10.86,.97,5.96},Signal);
    for (double S:{-1.,1.})
    {
        Key.Box({0,1.83,S*.87},{4.32,.19,.62},Ink,{S*-26,0,0});
        for (int I=0;I<3;++I) Key.Box({S*(3.74+I*.46),1.83,0},{.21,.17,3.7},Primer);
    }
    Key.Box({-1.89,1.83,0},{.62,.19,4.1},Ink);
    Desk.Box({-3,6.59,-23.8},{4.1,1.5,4.1},Ink);
    Desk.Box({-3,7.45,-23.8},{3.3,.52,3.3},Nickel);
    Pilot=Lab::Box(*G,Reader+FVector(-3,7.84,-23.8),{2.57,.79,2.57},{},TEXT("/Game/Factory/M_Stop"));
}
