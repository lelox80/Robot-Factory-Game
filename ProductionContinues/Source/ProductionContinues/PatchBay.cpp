#include "PatchBay.h"
#include "FactoryGame.h"

namespace
{
constexpr double DoorPlateScale = 1.2;
constexpr double Cm = DoorPlateScale / 16.;
constexpr double GripDepth = 12.;
constexpr double Gland = -16.;
constexpr double HingeX = -10.2;
constexpr double RejectDuration = 1.3;
constexpr double SeatingDuration = .11;
const FLinearColor Paint(.119f,.225f,.216f), Lip(.195f,.319f,.286f), Enamel(.051f,.105f,.101f);
const FLinearColor Rubber(.012f,.018f,.016f), Steel(.33f,.377f,.336f), Brass(.51f,.31f,.10f);
const FLinearColor Ivory(.78f,.698f,.49f), Orange(.92f,.184f,.021f), Yellow(.976f,.596f,.043f);
const FLinearColor Jacket[] = {Orange,FLinearColor(.045f,.395f,.714f),Yellow};

FVector Face(FVector2D Pixel, double Depth)
{
    return {-Depth, (Pixel.X-512.)*Cm, (400.-Pixel.Y)*Cm};
}

void Fastener(FLabParts& P, FVector Center)
{
    P.Disc(Center,.68,.34,Steel);
    P.Box(Center-FVector(.19,0,0),{.06,.95,.16},Rubber,{0,0,31});
}

// Rolled sheet with gaps between the folded louvres and a dark insect screen behind.
void FabricateDoor(FLabParts& P, int Side)
{
    const double Y = Side == 0 ? 20.5 : -20.5;
    P.Box({0,Y,-9.5},{1.4,40,47},Paint);
    P.Box({0,Y,29.5},{1.4,40,7},Paint);
    P.Box({.6,Y,20},{.2,25,12},Rubber);
    for (double Sign : {-1.,1.})
    {
        P.Box({0,Y+Sign*16.,20},{1.4,8,12},Paint);
        P.Box({1.2,Y+Sign*18.6,0},{1.,1.2,64},Enamel);
        P.Box({1.2,Y,Sign*31.6},{1.,36,1.2},Enamel);
        P.Box({-.82,Y,Sign*31.8},{.26,38,.44},Lip);
        for (double Z : {-29.,29.}) Fastener(P,{-.82,Y+Sign*16.5,Z});
    }
    for (int I=0; I<4; ++I)
    {
        const double Z = 14.+3.*I;
        P.Box({0,Y,Z+2.35},{1.4,24,1.3},Paint);
        P.Box({-1.11,Y,Z+1.48},{.51,24,1.54},Lip,{-42,0,0});
    }
    P.Box({-.78,Y,-24},{.2,40,1.8},Orange);
    P.Box({-.79,Y,-25.6},{.2,40,.44},Ivory);
    // Bare metal at the meeting edges and small breaks in the old safety stripe.
    const double Inward = Side == 0 ? 1. : -1.;
    for (int I=0; I<8; ++I)
    {
        const double Edge = Y+Inward*(19.62-.18*(I%3));
        P.Box({-.78,Edge,10.-I*3.48},{.18,.31+.19*(I%3),.7+.3*(I%5)},I%2 ? Steel : Enamel);
        P.Box({-.89,Y-15.+(I*19+Side*11)%32,-24.76+.31*(I%3)},
              {.11,.55+.23*(I%4),.26+.1*(I%3)},I%3 ? Paint : Enamel);
    }
    for (double Sign : {-1.,1.})
    {
        const double Stain=Y-Inward*18.;
        P.Box({-.76,Stain,Sign*21.-1.4},{.15,1.2,5.1},Enamel);
        P.Box({-.79,Stain+Inward*.8,Sign*21.-2.2},{.2,.39,6.6},Enamel);
    }

    if (Side == 0)
    {
        // Raised porcelain high voltage plaque and a black lightning flash.
        P.Box({-.94,Y,-3},{.55,20,20},Rubber,{0,0,45});
        P.Box({-1.26,Y,-3},{.23,17,17},Yellow,{0,0,45});
        P.Box({-1.46,Y-.26,.78},{.19,2.4,8.9},Rubber,{0,0,32});
        P.Box({-1.48,Y,-3},{.17,6.45,1.87},Rubber,{0,0,-12});
        P.Box({-1.47,Y+.13,-6.62},{.2,1.7,9.3},Rubber,{0,0,33});
        P.Box({-1.48,Y-2.45,-8.71},{.2,.96,4.1},Rubber,{0,0,-4});
        P.Box({-1.49,Y-1.1,-9.62},{.21,.95,4.},Rubber,{0,0,66});
        for (double Sign : {-1.,1.}) Fastener(P,{-1.49,Y+Sign*10,-3});
        return;
    }

    // Stamped R 04 stock code, with the latch spindle to its left.
    const double Tag = Y+3.;
    P.Box({-.91,Tag,0},{.5,20,9},Rubber);
    P.Box({-1.23,Tag,0},{.17,19,8},Ivory);
    auto Stroke = [&](double U,double Z,double W,double H,double Angle=0.)
    {
        P.Box({-1.36,Tag+U,Z},{.13,W,H},Enamel,{0,0,Angle});
    };
    Stroke(-7,0,1,6);
    Stroke(-5.4,2.5,3.8,1);
    Stroke(-4.,1.25,1,2.5);
    Stroke(-5.4,0,3.8,1);
    Stroke(-4.75,-1.45,1,3.25, -31);
    for (double Sign : {-1.,1.})
    {
        Stroke(.5+Sign*1.65,0,1,6);
        Stroke(.5,Sign*2.5,3.3,1);
    }
    Stroke(6.7,0,1,6);
    Stroke(4.1,1.15,1,3.7);
    Stroke(5.5,-.4,3.8,1);
    P.Disc({-1.,-34,0},4.75,.7,Rubber);
    P.Disc({-1.55,-34,0},4.1,.56,Steel);
    P.Disc({-1.95,-34,0},3.,.36,Enamel);
    P.Box({-1.3,-34,6.1},{1.3,1.1,1.4},Orange);
}

// One continuous sleeve. The short fixed loom crosses before the strain reliefs.
// Loose leads bow out from the panel in different planes to clear one another.
void Sleeve(FLabParts& P,FVector From,FVector To,FLinearColor Color,double Bow,double Sag)
{
    constexpr int Steps = 12;
    FVector A=From;
    for (int I=1; I<=Steps; ++I)
    {
        const double T = double(I)/Steps;
        const double Curve = 4.*T*(1.-T);
        const FVector B = From + FVector((To.X-From.X)*T-Bow*Curve, (To.Y-From.Y)*T,
            (To.Z-From.Z)*T*T*(3.-2.*T)-Sag*Curve);
        const FVector Cap = (B-A).GetSafeNormal()*.15;
        P.Rod(A-Cap,B+Cap,.72,Color);
        A=B;
    }
}
}

void FPatchBay::Setup(FFactoryGame& G, FLabSurface& Panel, FVector Center, FRotator Facing)
{
    Frame=FTransform(Facing,Center);
    Panel.Setup(G,Center,Facing,DoorPlateScale,true);
    Shell.Init(G,Center,Facing);
    Lamps.Init(G,Center,Facing);
    Shell.Box({21,0,0},{41,84,71},Paint);
    Shell.Box({20,0,-41.25},{38,74,11.5},Enamel);
    Shell.Box({-.16,0,-40.8},{2.5,77,8.5},Paint);
    for (double S : {-1.,1.})
    {
        Shell.Box({-4.,S*40.2,0},{9.,3.6,71},Enamel);
        Shell.Box({-4.,0,S*32.75},{9.,76.8,5.5},Enamel);
        Shell.Box({-8.6,0,S*34.3},{1.,84,2.4},Lip);
        Shell.Box({-8.6,S*41.4,0},{1.,1.2,66.2},Lip);
        for (double Z : {-21.,21.})
        {
            Shell.Rod({HingeX,S*40.8,Z-5.8},{HingeX,S*40.8,Z+5.8},1.06,Steel);
            Shell.Rod({HingeX,S*40.8,Z-3.1},{HingeX,S*40.8,Z+3.1},1.32,Enamel);
        }
        Fastener(Shell,{-1.46,S*34.,-41});
    }
    for (int Side=0; Side<2; ++Side)
    {
        Doors[Side].Init(G,Center,Facing);
        FabricateDoor(Doors[Side],Side);
        // Moving leaves occlude the neighbouring switches and sight lines.
        // They never push or trap the character during a quick start.
        Shields[Side]=Lab::Box(G,Center,{1.45,40.5,66},Facing,nullptr);
        Shields[Side]->SetActorHiddenInGame(true);
        auto* Mask=Shields[Side]->GetStaticMeshComponent();
        Mask->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mask->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mask->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    Latch.Init(G,Center,Facing);
    Latch.Disc({-2.48,0,0},2.1,1.1,Brass);
    Latch.Box({-3.38,0,-3.63},{2.,3.3,11.4},Rubber);
    Latch.Box({-3.98,0,-4.75},{1.57,2.87,8.15},Orange);
    Fastener(Latch,{-4.43,0,.26});

    for (int I=0; I<Count; ++I)
    {
        const int Source=Destination(I);
        const double Z=Face(Socket(false,I),0).Z;
        const double FeedZ=Face(Socket(false,Source),0).Z;
        const FVector Park=Face(Socket(false,I),0);
        const FVector Load=Face(Socket(true,I),0);
        const FLinearColor Color=Jacket[Source];
        Shell.Disc({-.73,-27.1,FeedZ},2.,1.5,Rubber);
        Sleeve(Shell,{-1.55,-27.1,FeedZ},{-2.5,Gland,Z},Color,I==0?2.45:.3,0.);
        Shell.Disc({-1.13,Gland,Z},1.95,2.26,Steel);
        Shell.Disc({-2.36,Gland,Z},1.38,.67,Rubber);
        Shell.Disc(Park-FVector(.63,0,0),3.7,1.3,Enamel);
        Shell.Disc(Park-FVector(1.38,0,0),2.7,.3,Rubber);
        Shell.Disc(Load-FVector(.56,0,0),3.92,1.15,Rubber);
        Shell.Disc(Load-FVector(1.39,0,0),3.36,.71,Steel);
        Shell.Disc(Load-FVector(1.94,0,0),2.47,.45,Brass);
        Shell.Disc(Load-FVector(2.2,0,0),1.87,.13,Rubber);
        Shell.Box({-.8,11.+I*8.,24.75},{1.6,5.7,4.6},Rubber);
        Shell.Box({-1.64,11.+I*8.,24.75},{.2,4.1,2.8},Enamel);
        LastTip[I]=FVector::ZeroVector;
        Cables[I].Init(G,Center,Facing);
        auto& Plug=Plugs[I];
        Plug.Init(G,Center,Facing);
        Plug.Disc({4.97,0,0},1.33,3.,Brass);
        Plug.Disc({2.55,0,0},2.46,2.1,Rubber);
        Plug.Disc({1.32,0,0},2.92,1.7,Color);
        Plug.Disc({.42,0,0},2.55,.76,Rubber);
        Plug.Disc({0,0,0},2.08,.44,Color);
        Plug.Disc({-.31,0,0},.87,.33,Rubber);
        Plug.Disc({-.53,0,0},.49,.18,Steel);
    }
    Installed=true;
    Reset();
}

void FPatchBay::PoseDoors()
{
    if (!Installed) return;
    for (int I=0; I<2; ++I)
    {
        const double S = I==0 ? -1. : 1.;
        const double Swing = FMath::SmoothStep(I==0 ? .21 : .12,I==0 ? 1. : .93,Travel);
        const FQuat Rotation=Frame.GetRotation()*FRotator(0,-S*90.*Swing,0).Quaternion();
        const FVector Pivot=Frame.TransformPosition({HingeX,S*40.8,0});
        Doors[I].Move(Pivot,Rotation.Rotator());
        Shields[I]->SetActorLocationAndRotation(Pivot+Rotation.RotateVector({0,-S*20.5,0}),Rotation);
        if (I==1)
        {
            const double Roll=-76.*FMath::SmoothStep(0.,.18,Travel);
            Latch.Move(Pivot+Rotation.RotateVector({0,-34,0}),(Rotation*FRotator(0,0,Roll).Quaternion()).Rotator());
        }
    }
}

void FPatchBay::PoseLeads()
{
    if (!Installed) return;
    int State=0;
    for (int I=0; I<Count; ++I)
    {
        const bool Patched=Links[I]!=INDEX_NONE;
        const FVector Rest=Face(Socket(false,I),SocketDepth());
        FVector Tip=Patched ? Face(Socket(true,Links[I]),SocketDepth()) : Rest;
        if (Held==I) Tip=Face(Cursor,GripDepth);
        else if (Failed() && FaultLeft==I)
        {
            const double T=FMath::SmoothStep(0.,.36,RejectDuration-FaultTime);
            Tip=FMath::Lerp(Face(Socket(true,FaultRight),SocketDepth()),Rest,T);
            Tip.X-=6.*4.*T*(1.-T);
        }
        else if (Patched && I==Inserting)
            Tip.X-=4.5*FMath::SmoothStep(0.,SeatingDuration,InsertionTime);
        else if (!Patched && Hot==I) Tip.X-=.55;
        if (Patched) State|=1<<Links[I];
        if (LastTip[I].Equals(Tip,.025)) continue;
        LastTip[I]=Tip;
        Plugs[I].Move(Frame.TransformPosition(Tip),Frame.Rotator());
        Cables[I].ResetPieces();
        const double Span=FMath::Clamp((Tip.Y-Gland)/38.,0.,1.);
        const FVector End=Tip+FVector(1.19,-2.62,-.52);
        Sleeve(Cables[I],{-2.62,Gland,Rest.Z},End,Jacket[Destination(I)],1.+(1.+I*2.)*Span,2.7+3.*Span);
    }
    // The lower three bits represent the green lenses. The upper three mark a rejection.
    if (Failed()) State|=1<<(Count+FaultRight);
    if (PilotState==State) return;
    PilotState=State;
    Lamps.ResetPieces();
    for (int I=0; I<Count; ++I)
        if ((State & (1<<I)) || (Failed() && I==FaultRight))
            Lamps.Glow({-1.88,11.+I*8.,24.75},{.44,4.,2.7},
                (State & (1<<I)) ? TEXT("/Game/Factory/M_Status") : TEXT("/Game/Factory/M_Stop"));
}

void FPatchBay::Reset()
{
    for (int& Cable:Links) Cable=INDEX_NONE;
    Held=Hot=FaultLeft=FaultRight=Inserting=INDEX_NONE;
    FaultTime=Travel=InsertionTime=0;
    Unlatched=false;
    PoseDoors();
    PoseLeads();
}

#if !UE_BUILD_SHIPPING
void FPatchBay::PrepareTest()
{
    Reset();
    for (int I=0; I<Count; ++I) Links[I]=Destination(I);
    Unlatched=true;
    Travel=1.;
    PoseDoors();
    PoseLeads();
}
#endif

FVector2D FPatchBay::Socket(bool Right, int Index) const
{
    return FVector2D(Right ? 806 : 384, 236+164*Index);
}

int FPatchBay::Destination(int Left) const
{
    // The stamped feed letters are in alphabetical order before the loom crosses.
    constexpr int Loom[Count] = {2, 0, 1};
    return Left >= 0 && Left < Count ? Loom[Left] : INDEX_NONE;
}

int FPatchBay::Link(int Left) const
{
    return Left >= 0 && Left < Count ? Links[Left] : INDEX_NONE;
}

int FPatchBay::Connected() const
{
    int Total = 0;
    for (int Cable : Links)
        if (Cable != INDEX_NONE) ++Total;
    return Total;
}

int FPatchBay::Occupant(int Id) const
{
    if (Id < Count) return Link(Id) == INDEX_NONE ? INDEX_NONE : Id;
    for (int Left = 0; Left < Count; ++Left)
        if (Links[Left] == Id - Count) return Left;
    return INDEX_NONE;
}

int FPatchBay::Hit(FVector2D Point) const
{
    for (int Id = 0; Id < Count * 2; ++Id)
        if ((Point - Socket(Id >= Count, Id % Count)).SizeSquared() <= 72 * 72)
            return Id;
    return INDEX_NONE;
}

void FPatchBay::Update(const FLabInput& Input)
{
    const bool Press=Input.Left || Input.Use;
    if (!Open())
    {
        if (Input.Enabled && Input.Hover && Press) Unlatched=true;
        if (Unlatched)
        {
            Travel=FMath::Min(1.,Travel+Input.Dt/.55);
            PoseDoors();
        }
        // Never allow an opening click to pass through the moving leaves.
        return;
    }
    const bool Live=Input.Hover && Input.Enabled && !Solved();
    FaultTime=FMath::Max(0.,FaultTime-Input.Dt);
    InsertionTime=FMath::Max(0.,InsertionTime-Input.Dt);
    Hot=Live ? Hit(Input.AtDepth(SocketDepth())) : INDEX_NONE;
    if (!Live) Held=INDEX_NONE;
    else if (Input.Right)
    {
        // A cancelled plug must never dislodge a neighbour underneath it.
        const int Existing=Occupant(Hot);
        if (!Holding() && Existing!=INDEX_NONE) Links[Existing]=INDEX_NONE;
        Held=INDEX_NONE;
        FaultTime=0;
    }
    else if (Press && Hot!=INDEX_NONE && Occupant(Hot)==INDEX_NONE)
    {
        if (Hot<Count)
        {
            FaultTime=0;
            Held=Held==Hot ? INDEX_NONE : Hot;
        }
        else if (Holding())
        {
            const int Right=Hot-Count;
            if (Destination(Held)==Right)
            {
                Links[Held]=Right;
                Inserting=Held;
                InsertionTime=SeatingDuration;
            }
            else
            {
                FaultLeft=Held;
                FaultRight=Right;
                FaultTime=RejectDuration;
            }
            Held=INDEX_NONE;
        }
    }
    if (Holding())
    {
        const FVector2D Aim=Input.AtDepth(GripDepth);
        Cursor={FMath::Clamp(Aim.X,90.,934.), FMath::Clamp(Aim.Y,122.,686.)};
    }
    PoseLeads();
}

// The backplate is printed once. Connection state lives entirely in the plugs and pilot lamps.
void FPatchBay::Draw(FLabCanvas& C) const
{
    C.Rect(0,0,1024,800,Enamel);
    C.Rect(14,14,996,772,Paint);
    C.Rect(20,21,984,758,Enamel);
    C.Rect(36,32,552,80,Rubber);
    C.Text(TEXT("R04   AUX SUPPLY"),58,71,5,Ivory);
    C.Rect(36,121,952,6,Orange);
    for (int X : {384,806})
    {
        C.Rect(X-74,149,148,504,Rubber);
        C.Rect(X-71,151,142,498,Steel);
        C.Rect(X-66,155,132,490,Paint);
        for (int I=0; I<Count; ++I)
            C.Disc(X,Socket(false,I).Y,59,Enamel);
    }
    for (int I=0; I<Count; ++I)
    {
        const double Y=Socket(false,I).Y;
        const FString Label=FString::Printf(TEXT("%c"),'A'+I);
        for (int X : {72,949})
        {
            C.Rect(X-42,Y-47,84,94,Rubber);
            C.Rect(X-38,Y-43,76,86,Ivory);
            C.Text(Label,X-22,Y,9,Rubber);
        }
        C.Line(857,Y,907,Y,9,Steel);
        C.Line(114,Y,145,Y,9,Steel);
        C.Text(Label,591+I*8./Cm,72,5,Ivory);
    }
    C.Rect(36,670,952,5,Steel);
    C.Text(TEXT("FEED"),43,723,6,Ivory);
    C.Text(TEXT("LOAD"),837,723,6,Ivory);
    C.Rect(324,692,376,60,Rubber);
    C.Text(TEXT("TYPE  K-37"),373,723,5,Ivory);

    // Chipped coating along the rolled lips, away from the contact and legend areas.
    for (int I=0; I<72; ++I)
    {
        const int X=27+(I*163)%946;
        C.Rect(X,I%2 ? 767+I%6 : 20+I%5,4+(I*7)%23,2+I%6,I%4 ? Rubber : Brass);
    }
}
