#include "PatchBay.h"
#include "FactoryGame.h"

namespace
{
constexpr double DoorPlateScale = 1.2;
constexpr double Cm = DoorPlateScale / 16.;
constexpr double GripDepth = 12.;
constexpr double Gland = -16.;
constexpr double HingeX = -10.2;
constexpr double SwingDuration = .55;
constexpr double RejectDuration = 1.3;
constexpr double SeatingDuration = .11;
const FLinearColor Paint(.117f,.128f,.084f), Lip(.17f,.17f,.122f), Enamel(.063f,.067f,.049f);
const FLinearColor Rubber(.012f,.016f,.013f), Steel(.277f,.26f,.204f), Brass(.38f,.23f,.077f);
const FLinearColor Ivory(.686f,.596f,.406f), Orange(.706f,.138f,.021f), Yellow(.68f,.421f,.042f);
const FLinearColor Jacket[] = {Orange,FLinearColor(.043f,.29f,.512f),Yellow};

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
    P.Box({.6,Y,20},{.2,22,12},Rubber);
    for (double Sign : {-1.,1.})
    {
        P.Box({0,Y+Sign*15.5,20},{1.4,9,12},Paint);
        P.Box({1.2,Y+Sign*18.6,0},{1.,1.2,64},Enamel);
        P.Box({1.2,Y,Sign*31.6},{1.,36,1.2},Enamel);
    }
    for (int I=0; I<3; ++I)
    {
        const double Z = 14.+4.*I;
        P.Box({0,Y,Z+3.1},{1.4,22,1.8},Paint);
        P.Box({-1.11,Y,Z+1.94},{.51,22,1.98},Lip,{-42,0,0});
    }
    if (Side == 0)
    {
        // The hazard mark identifies the enclosure independently of its downstream machine.
        P.Box({-.94,Y,-3},{.55,15.8,15.8},Rubber,{0,0,45});
        P.Box({-1.26,Y,-3},{.23,13.8,13.8},Yellow,{0,0,45});
        P.Box({-1.46,Y-.2,0},{.19,2.,7.1},Rubber,{0,0,32});
        P.Box({-1.48,Y,-3},{.17,5.2,1.67},Rubber,{0,0,-12});
        P.Box({-1.47,Y+.1,-5.9},{.2,1.5,7.44},Rubber,{0,0,33});
        P.Box({-1.48,Y-1.96,-7.56},{.2,.88,3.3},Rubber,{0,0,-4});
        P.Box({-1.49,Y-.88,-8.29},{.21,.88,3.2},Rubber,{0,0,66});
        return;
    }
    P.Disc({-1.,-34,0},4.75,.7,Rubber);
    P.Disc({-1.55,-34,0},4.1,.56,Steel);
    P.Disc({-1.95,-34,0},3.,.36,Enamel);
    P.Box({-1.3,-34,6.1},{1.3,1.1,1.4},Orange);
}

// One continuous sleeve. The short fixed loom crosses before the strain reliefs.
// Loose leads bow out from the panel in different planes to clear one another.
void Sleeve(FLabParts& P,FVector From,FVector To,FLinearColor Color,double Bow,double Sag)
{
    constexpr int Steps = 10;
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

    // Both leaves are spring loaded. Pull the bar under the sockets to release their stays.
    Shell.Box(Face(ClosePoint(),.6),{1.2,17.5,4.7},Rubber);
    Pull.Init(G,Center,Facing);
    Pull.Box({0,0,0},{1.85,15.,2.7},Orange);
    for (double S : {-1.,1.})
        Pull.Rod({0,S*6.25,0},{4.8,S*6.25,0},.74,Steel);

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
    const double Tug=Closing() ? FMath::Sin(UE_DOUBLE_PI*FMath::Min(1.,(1.-Travel)*3.)) : 0.;
    Pull.Move(Frame.TransformPosition(Face(ClosePoint(),CloseDepth()+1.15*Tug)),Frame.Rotator());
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
        // Only the top plug crosses the others. Both routing planes clear the folded door lips.
        const double Bow=I==0 ? 1. : 1.+2.35*Span;
        Sleeve(Cables[I],{-2.62,Gland,Rest.Z},End,Jacket[Destination(I)],Bow,2.7+3.*Span);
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

void FPatchBay::SettleLeads()
{
    Held=Hot=FaultLeft=FaultRight=Inserting=INDEX_NONE;
    FaultTime=InsertionTime=0;
    Cursor=FVector2D::ZeroVector;
    PoseLeads();
}

void FPatchBay::Reset()
{
    for (int& Cable:Links) Cable=INDEX_NONE;
    Travel=0;
    Unlatched=false;
    SettleLeads();
    PoseDoors();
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

bool FPatchBay::OnPull(const FLabInput& Input) const
{
    const FVector2D Delta=Input.AtDepth(CloseDepth())-ClosePoint();
    return FMath::Abs(Delta.X)<=122 && FMath::Abs(Delta.Y)<=54;
}

const TCHAR* FPatchBay::Help(const FLabInput& Input) const
{
    if (!Input.Hover || Opening() || Closing()) return nullptr;
    if (Closed()) return Input.Enabled || Solved() ? TEXT("[E]  Open cabinet") : TEXT("Signal lock required");
    if (OnPull(Input)) return TEXT("[E]  Close cabinet");
    if (Solved() || !Input.Enabled) return TEXT("[R]  Close cabinet");
    return Holding() ? TEXT("[E]  Insert plug      RMB  Cancel      [R]  Close cabinet") :
                       TEXT("[E]  Take plug      RMB  Unplug      [R]  Close cabinet");
}

void FPatchBay::Update(const FLabInput& Input, bool ClosePressed)
{
    const bool Press=Input.Left || Input.Use;
    if (Input.Hover)
    {
        if (Closed() && Press && (Input.Enabled || Solved())) Unlatched=true;
        else if (Open() && (ClosePressed || (Press && OnPull(Input))))
        {
            Unlatched=false;
            SettleLeads();
        }
    }
    if (Opening() || Closing())
    {
        const double Stop=Unlatched ? 1. : 0.;
        Travel=FMath::FInterpConstantTo(Travel,Stop,FMath::Max(0.,Input.Dt),1./SwingDuration);
        if (FMath::IsNearlyEqual(Travel,Stop,1.e-6)) Travel=Stop;
        PoseDoors();
        // Consume input for the entire swing, including the frame that reaches the stop.
        return;
    }
    if (Closed()) return;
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
    C.Text(TEXT("AUX SUPPLY"),50,71,6,Ivory);
    C.Rect(36,121,952,5,Steel);
    for (int X : {384,806})
    {
        C.Rect(X-72,149,144,495,Rubber);
        C.Rect(X-67,154,134,485,Paint);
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
    C.Text(TEXT("FEED"),43,723,6,Ivory);
    C.Text(TEXT("LOAD"),837,723,6,Ivory);
    C.Text(TEXT("CLOSE"),454,666,4,Ivory);
}
