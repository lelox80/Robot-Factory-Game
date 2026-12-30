#include "CRTMonitor.h"
#include "FactoryGame.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace CRTMonitor
{
namespace
{
const FLinearColor Seal(.012f,.018f,.018f), Graphite(.066f,.078f,.070f);
const FLinearColor Ivory(.57f,.476f,.302f), Alloy(.297f,.296f,.237f), Rust(.233f,.082f,.025f);
const FLinearColor Letter(.94f,.845f,.64f);
constexpr int Segments=64;

// Superellipse sections form the rounded mask, stepped gasket, rolled rim
// and tapered rear shell. The actual glass is a shallow paraboloid.
FVector2D Outline(int Index,double Exponent)
{
    const double Angle=UE_DOUBLE_TWO_PI*Index/Segments;
    const double Y=FMath::Cos(Angle), Z=FMath::Sin(Angle);
    const double Sum=FMath::Pow(FMath::Abs(Y),Exponent)+FMath::Pow(FMath::Abs(Z),Exponent);
    return FVector2D(Y,Z)/FMath::Pow(Sum,1./Exponent);
}

FVector LensPoint(int Index,double Radius)
{
    const auto P=Outline(Index,7.)*Radius;
    const double Y=26.*P.X, Z=19.5*P.Y;
    return {-2.9+(Y*Y+Z*Z)/382.,Y,TubeZ+Z};
}

// The display receives the text-protection stencil. Keep the surrounding
// enamel on a second mesh, subject to the same retro filter as its neighbours.
UStaticMesh* Surface(FFactoryGame& Game,bool Display)
{
    static TWeakObjectPtr<UStaticMesh> Cache[2];
    auto& Saved=Cache[int(Display)];
    if (Saved.IsValid()) return Saved.Get();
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
    auto* Enamel=Game.Asset<UMaterialInterface>(TEXT("/Game/Kits/Terminal/M_BenchEnamel"));
    auto Section=[&](FName Name,FLinearColor Color){
        const auto ID=Mesh.CreatePolygonGroup();
        Attr.GetPolygonGroupMaterialSlotNames()[ID]=Name;
        auto* Finish=UMaterialInstanceDynamic::Create(Enamel,Result);
        Finish->SetVectorParameterValue("Color",Color);
        auto& Slot=Result->GetStaticMaterials().Emplace_GetRef(Finish,Name);
        // Fast runtime builds have no editor UV analysis. Supply the approximate
        // physical width of one UV tile for streaming on cooked clients.
        Slot.UVChannelData=FMeshUVChannelInfo(Display?64.f:100.f);
        return ID;
    };
    auto Triangle=[&](FPolygonGroupID ID,FVector A,FVector B,FVector C,bool Tube=false){
        const FVector Face=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
        FVertexInstanceID V[3];
        int Corner=0;
        for (const FVector& P : {A,B,C})
        {
            const auto Node=Mesh.CreateVertex();
            Positions[Node]=FVector3f(P);
            const auto I=Mesh.CreateVertexInstance(Node);
            V[Corner++]=I;
            const auto N=Tube?FVector(-191.,P.Y,P.Z-TubeZ).GetSafeNormal():Face;
            const auto Axis=FMath::Abs(N.Y)<.95?FVector::RightVector:FVector::ForwardVector;
            Normals[I]=FVector3f(N);
            Tangents[I]=FVector3f(FVector::VectorPlaneProject(Axis,N).GetSafeNormal());
            Signs[I]=1.f;
            FVector2D UV;
            if (Tube) UV={512.+384.*P.Y/26.,296.-288.*(P.Z-TubeZ)/19.5};
            else if (Display) UV={512.+16.*P.Y,704.-16.*(P.Z-DeckZ)};
            else UV={512.+(P.Y+P.X*.25)*10.,480.-(P.Z-TubeZ+P.X*.24)*12.};
            UVs.Set(I,0,FVector2f(UV.X/1024.,UV.Y/800.));
        }
        Mesh.CreateTriangle(ID,V);
    };
    if (Display)
    {
        const auto Panel=Section("Tube",FLinearColor::White);
        constexpr int Rings=9;
        for (int I=0;I<Segments;++I)
            for (int J=0;J<Rings;++J)
            {
                const double Inner=double(J)/Rings, Outer=double(J+1)/Rings;
                const auto A=LensPoint(I,Inner), B=LensPoint(I,Outer);
                const auto C=LensPoint(I+1,Outer), D=LensPoint(I+1,Inner);
                Triangle(Panel,A,B,C,true);
                if (J) Triangle(Panel,A,C,D,true);
            }
        const FVector A(-DeckDepth,-31.94,DeckZ-5.94), B(-DeckDepth,31.94,DeckZ-5.94);
        const FVector Height(0,0,11.88);
        Triangle(Panel,A,B,B+Height);
        Triangle(Panel,A,B+Height,A+Height);
    }
    else
    {
        const auto Rubber=Section("Seal",Seal), Shadow=Section("Charcoal",Graphite);
        const auto Lip=Section("Trim",Alloy), Case=Section("Enamel",Ivory);
        struct FProfile { double X,Y,Z,Exponent; FPolygonGroupID Surface; };
        const FProfile Stations[]={
            {-.3,26.42,19.92,7.,Rubber}, {-2.12,27.3,20.8,7.5,Shadow},
            {-2.32,27.7,21.2,8.,Rubber}, {-2.42,28.,21.5,8.,Lip},
            {-2.4,28.6,22.1,8.5,Rubber}, {-3.25,29.3,22.5,9.,Shadow},
            {-3.28,33.8,23.,15.,Case}, {-2.67,34.8,23.7,15.,Case},
            {-1.,35.5,24.,15.,Case}, {4.7,35.5,24.,15.,Case},
            {5.,35.,23.5,15.,Lip}, {5.8,35.,23.5,15.,Rubber},
            {6.1,35.4,23.9,15.,Shadow}, {18.,35.15,23.6,15.,Shadow},
            {34.,27.,20.,10.,Shadow}, {43.,26.,19.,10.,Shadow},
            {44.,25.,18.,10.,Rubber}
        };
        for (int I=0;I<Segments;++I)
        {
            FVector A=LensPoint(I,1.), D=LensPoint(I+1,1.);
            for (const auto& Band:Stations)
            {
                auto Point=[&](int Index){
                    const auto P=Outline(Index,Band.Exponent);
                    return FVector(Band.X,P.X*Band.Y,TubeZ+P.Y*Band.Z);
                };
                const auto B=Point(I), C=Point(I+1);
                Triangle(Band.Surface,A,B,C);
                Triangle(Band.Surface,A,C,D);
                A=B;
                D=C;
            }
            Triangle(Rubber,D,A,{44.,0,TubeZ});
        }
    }
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bMarkPackageDirty=false;
    Params.bCommitMeshDescription=false;
    if (!ensure(Result->BuildFromMeshDescriptions({&Mesh},Params))) return nullptr;
    Saved=Result;
    return Result;
}
}

void Install(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing)
{
    Plate.Setup(Game,Center,Facing,1.,true);
    Plate.Phosphor(126,6,898,586);
    if (FApp::CanEverRender())
    {
        auto* Screen=Plate.Glass->GetStaticMeshComponent();
        Screen->SetStaticMesh(Surface(Game,true));
        Screen->SetMaterial(0,Plate.Finish);
        auto* Hood=Lab::Mesh(Game,TEXT("/Engine/BasicShapes/Cube"),Center,Facing);
        Hood->GetStaticMeshComponent()->SetStaticMesh(Surface(Game,false));
    }
    FLabParts Parts;
    Parts.Init(Game,Center,Facing);
    // The feet bridge a real shadow gap above the separate playback deck.
    Parts.Box({18,0,DeckZ},{44,69,14.4},Graphite);
    Parts.Box({-4.9,0,DeckZ},{2.,67.,13.9},Ivory);
    Parts.Box({-5.75,0,DeckZ},{.39,65.1,12.68},Seal);
    for (double S:{-1.,1.})
    {
        Parts.Box({11,22*S,-14.5},{18,6,2.1},Seal);
        Parts.Box({25,23*S,-14.95},{11,6,2.3},Seal);
        Parts.Box({-4.25,S*34.7,DeckZ},{3.6,2.,14.44},Alloy);
        Parts.Box({17,S*35.,DeckZ},{39.,1.3,12.3},Alloy);
        for (double T:{-1.,1.})
        {
            const FVector Screw(-3.43,S*31.7,TubeZ+T*17.9);
            Parts.Disc(Screw,.82,.39,Graphite);
            Parts.Disc(Screw-FVector(.19,0,0),.55,.24,Alloy);
            Parts.Box(Screw-FVector(.329,0,0),{.09,.92,.19},Seal,{0,0,T*32.});
            Parts.Disc({-6.1,S*34.7,DeckZ+T*5.},.57,.35,Seal);
            Parts.Box({16.,S*35.68,DeckZ+T*4.4},{27.,.25,.5},Seal);
        }
        // Deep speaker slots, side convectors and the folded lid's exhaust.
        for (int I=0;I<18;++I)
        {
            Parts.Box({-3.41,S*31.9,TubeZ-12.75+1.5*I},{.4,3.8,.74},Seal);
            Parts.Box({-3.61,S*31.9,TubeZ-13.18+1.5*I},{.1,3.8,.15},Alloy);
            Parts.Box({11.8,S*35.22,TubeZ-11.+1.4*I},{8.5,.51,.73},Seal);
            Parts.Box({11.8,S*(2.5+1.42*I),TubeZ+23.8},{8.5,.83,.3},Seal);
        }
        Parts.Box({-5.97,0,DeckZ+6.57*S},{.21,64.5,.24},Alloy);
    }
    FRandomStream Wear(9421);
    for (int I=0;I<43;++I)
    {
        const double Y=Wear.FRandRange(-24,24);
        const double Z=(I%3?-1.:1.)*Wear.FRandRange(22.53,22.93);
        Parts.Box({-3.34,Y,TubeZ+Z},{.19,Wear.FRandRange(.23,2.1),Wear.FRandRange(.14,.41)},
            I%4?Alloy:Rust);
    }
}

void Picture(FLabCanvas& C,UTexture* Film)
{
    C.Rect(0,0,1024,800,{.093f,.114f,.097f});
    C.Rect(124,4,776,584,{.006f,.012f,.011f});
    if (Film) C.Image(Film,128,8,768,576);
}

void Glaze(FLabCanvas& C)
{
    for (int I=0;I<96;++I)
        C.Rect(128,8+I*6,768,1.3,{0,.016f,.007f,.27f});
    // A soft shadow under the gasket and a reflection of the top rail.
    for (int I=0;I<8;++I)
    {
        const FLinearColor Shade(.001f,.004f,.003f,.025f*(8-I));
        C.Rect(128+4*I,8,4,576,Shade);
        C.Rect(892-4*I,8,4,576,Shade);
        C.Rect(128,8+4*I,768,4,Shade);
        C.Rect(128,580-4*I,768,4,Shade);
    }
    for (int I=0;I<32;++I)
    {
        const double X=193.+I*9., Y=26.+.013*(I-29)*(I-29);
        C.Rect(X,Y,9.,3.,{.68f,.8f,.78f,.11f-.003f*I});
    }
}

void Legend(FLabCanvas& C,const FString& Text,double CenterY,double CenterZ,double Size)
{
    C.Text(Text,512.+16.*CenterY-(Text.Len()*6-1)*Size*.5,704.-16.*(CenterZ-DeckZ),Size,Letter);
}
}
