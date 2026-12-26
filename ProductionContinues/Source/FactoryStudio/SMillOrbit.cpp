#include "SMillOrbit.h"
#include "MillShape.h"
#include "InputCoreTypes.h"

namespace MillOrbit
{
using V=FVector2f;
static V Local(const FGeometry& G,const FPointerEvent& E){return V(G.AbsoluteToLocal(E.GetScreenSpacePosition()));}
static float Along(V P,V A,V B)
{
    const V AB=B-A;
    return V::DotProduct(P-A,AB)/FMath::Max(.00001f,AB.SizeSquared());
}
static float Distance(V P,V A,V B){return (P-A-(B-A)*FMath::Clamp(Along(P,A,B),0.f,1.f)).Size();}
static bool DoorTool(const FString& T){return T==TEXT("Door")||T==TEXT("Gate")||T==TEXT("Window");}
static bool Liftable(const FMillItem& I){return I.IsRoom()||I.Kind==TEXT("Shaft")||(I.bMounted&&I.Kind==TEXT("Vent"));}
static int32 SnapTo(double N,int32 Grid){return FMath::RoundToInt(N/Grid)*Grid;}
}
using namespace MillOrbit;

void SMillOrbit::Construct(const FArguments& Args)
{
    Session=Args._Session;
    Controls=Args._Controls.IsValid()?Args._Controls:MakeShared<FMillControls>();
    SetClipping(EWidgetClipping::ClipToBounds);
}
void SMillOrbit::Cancel(){Mode=EMode::Idle;bInside=false;Invalidate(EInvalidateWidgetReason::Paint);}
void SMillOrbit::Fit(){bFit=true;Invalidate(EInvalidateWidgetReason::Paint);}
void SMillOrbit::Isolate(bool Value){bSolo=Value;Invalidate(EInvalidateWidgetReason::Paint);}
void SMillOrbit::Tick(const FGeometry& G,double,float)
{
    Size=V(G.GetLocalSize());
    if(bFit&&Size.X>64&&Size.Y>64)Frame();
}
V SMillOrbit::Project(FVector Point) const
{
    const FVector P=Point-Pivot;
    float S,C;FMath::SinCos(&S,&C,Yaw);
    return Size*.5f+Pan+V(P.X*C-P.Y*S,(P.X*S+P.Y*C)*FMath::Sin(Pitch)-P.Z*FMath::Cos(Pitch))*Zoom;
}
FVector SMillOrbit::Plane(V Point,double Elevation) const
{
    const V P=(Point-Size*.5f-Pan)/Zoom;
    float S,C;FMath::SinCos(&S,&C,Yaw);
    const double Depth=(P.Y+(Elevation-Pivot.Z)*FMath::Cos(Pitch))/FMath::Sin(Pitch);
    return {Pivot.X+P.X*C+Depth*S,Pivot.Y-P.X*S+Depth*C,Elevation};
}
FIntPoint SMillOrbit::Snap(V Point) const
{
    const FVector At=Plane(Point,WorkZ());
    return {SnapTo(At.X,Session->Grid),SnapTo(At.Y,Session->Grid)};
}
void SMillOrbit::Frame()
{
    FBox Box(ForceInit);
    for(const auto& I:Session->Plan.Items)
    {
        Box+=FVector(I.X,I.Y,I.Z);Box+=FVector(I.Right(),I.Bottom(),I.Top());
    }
    if(!Box.IsValid){Box+=FVector(0,0,Session->Z);Box+=FVector(1800,1200,Session->Z+400);}
    Pivot=Box.GetCenter();Pan=V::ZeroVector;Zoom=1;
    V Range(300,200);
    for(int Mask=0;Mask<8;++Mask)
    {
        const auto P=Project({Mask&1?Box.Min.X:Box.Max.X,Mask&2?Box.Min.Y:Box.Max.Y,Mask&4?Box.Min.Z:Box.Max.Z})-Size*.5f;
        Range.X=FMath::Max(Range.X,FMath::Abs(P.X));Range.Y=FMath::Max(Range.Y,FMath::Abs(P.Y));
    }
    Zoom=FMath::Clamp(FMath::Min((Size.X-90)/(Range.X*2),(Size.Y-145)/(Range.Y*2)),.00025f,1.2f);
    bFit=false;
}
V SMillOrbit::Grip(const FMillItem& I) const
{
    const auto At=MillShape::Label(I);
    return Project({At.X,At.Y,double(I.Top())})-V(0,22);
}
int32 SMillOrbit::Pick(V P) const
{
    int32 Id=0;float Best=-1;
    const int32 Z=Session->Z;
    const FVector A=Plane(P,Z);
    for(const auto& I:Session->Plan.Items)
    {
        if(I.Z!=Z)continue;
        auto Hit=[&](float Score){if(Score>Best){Best=Score;Id=I.Id;}};
        if(I.IsOpening())
        {
            const double MinZ=Z+(I.Kind==TEXT("Window")?100:0);
            const auto L=Project(FVector(I.X,I.Y,MinZ)),R=Project(FVector(I.Right(),I.Bottom(),MinZ));
            const float T=FMath::Clamp((P.X-L.X)/(FMath::Abs(R.X-L.X)>.01f?R.X-L.X:.01f),0.f,1.f);
            const V B=L+(R-L)*T;
            const float Dist=Distance(P,B,B-V(0,(I.Top()-MinZ)*Zoom*FMath::Cos(Pitch)));
            if(Dist<8)Hit(100-Dist);
            continue;
        }
        const bool Base=MillShape::Contains(I,A.X,A.Y);
        if(I.IsRoom())
        {
            if(Base)Hit(10);
            const auto Roof=Plane(P,I.Top());
            if(MillShape::Contains(I,Roof.X,Roof.Y))Hit(5);
            // Each projected wall is a vertical extrusion of its floor edge.
            const V Up(0,I.H*Zoom*FMath::Cos(Pitch));
            for(int32 N=0;N<I.Sides();++N)
            {
                const auto From=I.Corner(N),To=I.Corner(N+1);
                const V L=Project(FVector(From.X,From.Y,Z)),R=Project(FVector(To.X,To.Y,Z));
                const float Edge=Distance(P,L,R);
                if(Edge<6)Hit(22-Edge);
                if(Distance(P,L-Up,R-Up)<6||Distance(P,L,L-Up)<5)Hit(24);
                if(FMath::Abs(R.X-L.X)<.001f)continue;
                const float T=(P.X-L.X)/(R.X-L.X);
                if(T<0||T>1)continue;
                const float Rise=L.Y+(R.Y-L.Y)*T-P.Y;
                if(Rise>=0&&Rise<=Up.Y)Hit(2+Rise/Up.Y);
            }
            continue;
        }
        // Orthographic ray versus the real box, including narrow shafts seen from the side.
        const FVector Start=I.Lift?Plane(P,I.BaseZ()):A;
        const auto Delta=Plane(P,I.Top())-Start;
        double Near=0,Far=1;
        auto Clip=[&](double X,double DX,double Min,double Max)
        {
            if(FMath::Abs(DX)<.00001)return X>=Min&&X<=Max;
            double U=(Min-X)/DX,W=(Max-X)/DX;
            Near=FMath::Max(Near,FMath::Min(U,W));Far=FMath::Min(Far,FMath::Max(U,W));return Near<=Far;
        };
        if(Clip(Start.X,Delta.X,I.X,I.Right())&&Clip(Start.Y,Delta.Y,I.Y,I.Bottom()))
            Hit((I.Kind==TEXT("Deck")?30:I.Kind==TEXT("Shaft")?60:40)+(Base?4:0)+Far);
    }
    return Id;
}

FMillItem SMillOrbit::Opening(V At) const
{
    // Intersect the cursor ray with wall planes on the active storey. Prefer the
    // opening whose mid-height passes nearest the cursor, even for an end wall.
    const int32 Z=Session->Z;
    const auto Base=Plane(At,Z),Ray=Plane(At,Z+1)-Base;
    FMillItem Best;
    Best.Kind=Best.Name=Session->Tool;Best.Z=Z;
    Best.H=Best.Kind==TEXT("Gate")?350:Best.Kind==TEXT("Window")?220:240;
    const int32 Width=Best.Kind==TEXT("Gate")?320:160;
    const double Aim=Best.Kind==TEXT("Window")?160:Best.H*.5;
    float Score=MAX_flt;
    for(const auto& I:Session->Plan.Items)if(I.IsRoom()&&I.Z<=Z&&I.Top()>Z)
    {
        auto Try=[&](bool Vertical,int32 Wall,int32 Lo,int32 Hi)
        {
            const double Perp=Vertical?Ray.X:Ray.Y;
            if(Hi-Lo<Width+40||FMath::Abs(Perp)<.0001)return;
            const double H=(Wall-(Vertical?Base.X:Base.Y))/Perp;
            if(H<-12/Zoom||H>Best.H+12/Zoom)return;
            const double U=Vertical?Base.Y+H*Ray.Y:Base.X+H*Ray.X;
            if(U<Lo-10/Zoom||U>Hi+10/Zoom)return;
            const int32 Mid=FMath::Clamp(SnapTo(U,Session->Grid),Lo+20+Width/2,Hi-20-Width/2);
            const V Anchor=Project(Vertical?FVector(Wall,Mid,Z+Aim):FVector(Mid,Wall,Z+Aim));
            const float Error=(At-Anchor).Size();
            if(Error>=Score)return;
            Score=Error;
            Best.W=Vertical?0:Width;Best.D=Vertical?Width:0;
            Best.X=Vertical?Wall:Mid-Width/2;Best.Y=Vertical?Mid-Width/2:Wall;
        };
        I.Walls([&](bool Vertical,int Line,int Lo,int Hi,int){Try(Vertical,Line,Lo,Hi);});
    }
    if(Score==MAX_flt)
    {
        auto XY=Snap(At); Best.X=XY.X;Best.Y=XY.Y;
    }
    return Best;
}

// Intersect the cursor ray with a room side. Where two walls coincide
// prefer the room facing the camera. R flips a mounted item to the other side.
TOptional<FMillItem> SMillOrbit::MountAt(V At,FMillItem Item) const
{
    const int32 Z=Session->Z;
    const auto Base=Plane(At,Z),Ray=Plane(At,Z+1)-Base;
    const bool Vent=Item.Kind==TEXT("Vent");
    const int32 Depth=Item.Turn%2?Item.D:Item.W;
    const int32 Width=Item.Turn%2?Item.W:Item.D;
    TOptional<FMillItem> Best;
    double Score=MAX_dbl;
    for(const auto& Room:Session->Plan.Items)
    {
        const bool Partition=Room.Kind==TEXT("Partition");
        if((!Room.IsRoom()&&!Partition)||Room.Z>Z)continue;
        const int32 Clearance=Room.Top()-(Partition?0:20)-Z;
        if(Clearance<25)continue;
        const int32 Height=Vent?Item.H:FMath::Min(Clearance,Item.H);
        if(Height>Clearance)continue;
        auto Try=[&](int32 Turn,int32 Wall,int32 Lo,int32 Hi,int32 Space)
        {
            const bool AlongY=Turn%2==0;
            const double Across=AlongY?Ray.X:Ray.Y;
            if(Hi-Lo<Width+40||FMath::Abs(Across)<.001||Space<50)return;
            const double HitZ=(Wall-(AlongY?Base.X:Base.Y))/Across;
            const double U=AlongY?Base.Y+HitZ*Ray.Y:Base.X+HitZ*Ray.X;
            const double Margin=FMath::Min(55.,9./Zoom);
            if(U<Lo-Margin||U>Hi+Margin||HitZ< -Margin||HitZ>Clearance+Margin)return;
            const int32 Start=FMath::Clamp(SnapTo(U,Session->Grid)-Width/2,Lo+20,Hi-20-Width);
            const int32 Sill=Vent?FMath::Clamp(SnapTo(HitZ-Height*.5,25),0,Clearance-Height):0;
            // Resolve projected crossings without preferring the first item in the plan.
            const double Cost=FMath::Abs(HitZ-Height*.5)+FMath::Abs(U-(Start+Width*.5))+
                ((Turn<2)==(Across>0)?0.:.25);
            if(Cost>=Score) return;
            Score=Cost;
            auto Out=Item;
            Out.bMounted=true;Out.Turn=Turn;Out.Lift=Sill;Out.H=Height;
            const int32 Length=FMath::Min(Depth,Space-10);
            Out.W=AlongY?Length:Width;Out.D=AlongY?Width:Length;
            Out.X=AlongY?Wall-(Turn==2?Length:0):Start;
            Out.Y=AlongY?Start:Wall-(Turn==3?Length:0);
            Best=Out;
        };
        if(Partition)
        {
            if(Room.D>Room.W)
                for(int T:{0,2})Try(T,Room.X+Room.W/2,Room.Y,Room.Bottom(),50010);
            else
                for(int T:{1,3})Try(T,Room.Y+Room.D/2,Room.X,Room.Right(),50010);
            continue;
        }
        Room.Walls([&](bool Vertical,int Line,int Lo,int Hi,int Sign)
        {
            const int32 Turn=(Vertical?0:1)+(Sign>0?0:2);
            const int32 Space=Vertical?(Sign>0?Room.Right()-Line:Line-Room.X):
                                       (Sign>0?Room.Bottom()-Line:Line-Room.Y);
            Try(Turn,Line,Lo,Hi,Space);
        });
    }
    return Best;
}

TOptional<FMillItem> SMillOrbit::Draft() const
{
    if((!bInside&&Mode!=EMode::Height)||Mode==EMode::Orbit||Mode==EMode::Pan)return {};
    if(Session->Plotting())return {};
    auto Assist=[&](FMillItem Item){return bSkipDock?Item:Session->Dock(Item);};
    if(Mode==EMode::Draw||Mode==EMode::Idle)
    {
        if(Session->Tool==TEXT("Select"))return {};
        if(DoorTool(Session->Tool))return Opening(Pointer);
        const auto At=Snap(Pointer);
        const bool Dragging=Mode==EMode::Draw&&(Pointer-Press).Size()>3;
        if(!bFree&&(Session->Tool==TEXT("Vent")||Session->Tool==TEXT("Ladder")))
        {
            const auto Prop=Session->NewItem(At,At);
            if(auto Mounted=MountAt(Dragging?Press:Pointer,Prop))
            {
                if(Dragging&&Prop.Kind==TEXT("Vent"))
                {
                    auto& M=Mounted.GetValue();
                    const auto Axis=Project({double(M.Right()),double(M.Bottom()),double(M.Z)})-
                        Project({double(M.Turn%2?M.Right():M.X),double(M.Turn%2?M.Y:M.Bottom()),double(M.Z)});
                    const auto Length=M.Turn%2?M.D:M.W;
                    const int32 Run=SnapTo(Along(Pointer-Press,V::ZeroVector,Axis)*Length*(M.Turn<2?1:-1),Session->Grid);
                    if(Run>0)
                    {
                        if(M.Turn==2)M.X+=Length-Run;
                        if(M.Turn==3)M.Y+=Length-Run;
                        if(M.Turn%2)M.D=Run;else M.W=Run;
                    }
                }
                return Mounted;
            }
        }
        return Assist(Session->NewItem(Dragging?Snap(Press):At,At));
    }
    if(Session->Selected!=Source.Id||(Pointer-Press).Size()<3)return {};
    auto I=Source;
    if(Session->Multi())
    {
        const FVector Delta=Plane(Pointer,I.Z)-Plane(Press,I.Z);
        I.X+=SnapTo(Delta.X,Session->Grid);I.Y+=SnapTo(Delta.Y,Session->Grid);
    }
    else if(Mode==EMode::Height)
    {
        const int Delta=SnapTo((Press.Y-Pointer.Y)/(Zoom*FMath::Cos(Pitch)),25);
        if(I.bMounted)
        {
            I.Lift=FMath::Max(0,Source.Lift+Delta);
            return I.Lift!=Source.Lift?TOptional<FMillItem>(I):TOptional<FMillItem>();
        }
        I.H=FMath::Max(25,Source.H+Delta);
        for(int Floor:Session->Plan.Floors)if(Floor>I.Z&&FMath::Abs(I.Top()-Floor)<=12)I.H=Floor-I.Z;
    }
    else if(Mode==EMode::Resize)
    {
        auto XY=Snap(Pointer);
        I.W=FMath::Max(10,XY.X-I.X);I.D=FMath::Max(10,XY.Y-I.Y);
    }
    else if(I.bMounted&&!bFree)
    {
        const auto Face=I.WallFace();
        const auto A=Project(FVector(Face.X,Face.Y,Face.Z)),B=Project(FVector(Face.Right(),Face.Bottom(),Face.Z));
        const int32 Offset=SnapTo(Along(Pointer-Press,V::ZeroVector,B-A)*(Face.W+Face.D),Session->Grid);
        if(Face.W)I.X+=Offset;else I.Y+=Offset;
    }
    else if(I.IsOpening())
    {
        const V A=Project(FVector(I.X,I.Y,I.Z)),B=Project(FVector(I.Right(),I.Bottom(),I.Z));
        const int32 Offset=SnapTo(Along(Pointer-Press,V::ZeroVector,B-A)*(I.W+I.D),Session->Grid);
        if(I.W)I.X+=Offset;else I.Y+=Offset;
    }
    else
    {
        if(I.CanMount()&&!bFree)
            if(auto Snapped=MountAt(Pointer,I))return Snapped;
        if(I.bMounted){I.bMounted=false;I.Lift=0;}
        const FVector Delta=Plane(Pointer,I.Z)-Plane(Press,I.Z);
        I.X+=SnapTo(Delta.X,Session->Grid);I.Y+=SnapTo(Delta.Y,Session->Grid);
        I=Assist(I);
    }
    if(I.W==Source.W&&I.D==Source.D&&I.X==Source.X&&I.Y==Source.Y&&I.H==Source.H&&I.bMounted==Source.bMounted)return {};
    return I;
}

FReply SMillOrbit::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if(Mode!=EMode::Idle)return FReply::Handled();
    Pointer=Press=Local(G,E);bInside=true;bFree=E.IsShiftDown();Button=E.GetEffectingButton();
    bSkipDock=E.IsAltDown();
    InitialPan=Pan;InitialYaw=Yaw;InitialPitch=Pitch;
    if(Button==EKeys::MiddleMouseButton||(Button==EKeys::RightMouseButton&&E.IsShiftDown()))Mode=EMode::Pan;
    else if(Button==EKeys::RightMouseButton)Mode=EMode::Orbit;
    else if(Button==EKeys::LeftMouseButton)
    {
        if(Session->Plotting()||(E.IsControlDown()&&Session->Tool==TEXT("Select")))
        {
            if(Session->Plotting())Session->Point(Snap(Pointer));
            else Session->Choose(Pick(Pointer),true);
            Invalidate(EInvalidateWidgetReason::Paint);
            return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse);
        }
        if(Session->Tool!=TEXT("Select"))Mode=EMode::Draw;
        else
        {
            if(const auto* Sel=Session->Current();Sel&&!Session->Multi()&&Liftable(*Sel))
            {
                const auto Diff=Pointer-Grip(*Sel);
                if(FMath::Abs(Diff.X)<45&&FMath::Abs(Diff.Y)<13)Mode=EMode::Height;
                else if(!Sel->Polygon()&&!Sel->bMounted&&(Pointer-Project(FVector(Sel->Right(),Sel->Bottom(),Sel->Z))).Size()<7)Mode=EMode::Resize;
            }
            if(Mode==EMode::Idle)
            {
                const int32 Id=Pick(Pointer);
                Session->Choose(Id,false);
                Mode=Id?EMode::Move:EMode::Orbit;
            }
            if(const auto* Sel=Session->Current())Source=*Sel;
        }
    }
    else return FReply::Unhandled();
    if(Mode==EMode::Orbit)
    {
        // Keep the part being inspected in view after zooming or panning.
        Pivot=Plane(Size*.5f,Session->Z);
        Pan=V::ZeroVector;
    }
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse).CaptureMouse(SharedThis(this));
}
FReply SMillOrbit::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    Pointer=Local(G,E);bInside=G.IsUnderLocation(E.GetScreenSpacePosition());bFree=E.IsShiftDown();
    bSkipDock=E.IsAltDown();
    const V Delta=Pointer-Press;
    if(Mode==EMode::Orbit)
    {
        const V Orbit=Controls->OrbitDelta(Delta);
        Yaw=FMath::UnwindRadians(InitialYaw+Orbit.X*.008f);
        Pitch=FMath::Clamp(InitialPitch+Orbit.Y*.007f,.12f,1.43f);
    }
    if(Mode==EMode::Pan)Pan=InitialPan+Controls->PanDelta(Delta);
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled();
}
FReply SMillOrbit::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if(Mode==EMode::Idle||Button!=E.GetEffectingButton())return FReply::Unhandled();
    OnMouseMove(G,E);
    const auto Item=Draft();Mode=EMode::Idle;
    if(Item)Session->Commit(*Item);
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled().ReleaseMouseCapture();
}
FReply SMillOrbit::OnMouseWheel(const FGeometry& G,const FPointerEvent& E)
{
    if(Mode!=EMode::Idle)return FReply::Handled();
    Pointer=Local(G,E);
    const FVector Anchor=Plane(Pointer,WorkZ());
    Zoom=FMath::Clamp(Zoom*FMath::Pow(1.17f,Controls->ZoomDelta(E.GetWheelDelta())),.00025f,3.0f);
    Pan+=Pointer-Project(Anchor);
    Invalidate(EInvalidateWidgetReason::Paint);return FReply::Handled();
}
void SMillOrbit::OnMouseLeave(const FPointerEvent& E){bInside=false;SLeafWidget::OnMouseLeave(E);Invalidate(EInvalidateWidgetReason::Paint);}
void SMillOrbit::OnMouseCaptureLost(const FCaptureLostEvent& E){Cancel();SLeafWidget::OnMouseCaptureLost(E);}
FCursorReply SMillOrbit::OnCursorQuery(const FGeometry& G,const FPointerEvent& E) const
{
    if(Mode==EMode::Orbit||Mode==EMode::Pan||Mode==EMode::Move)return FCursorReply::Cursor(EMouseCursor::GrabHandClosed);
    if(Session->Tool!=TEXT("Select"))return FCursorReply::Cursor(EMouseCursor::Crosshairs);
    const auto At=Local(G,E);
    if(const auto* I=Session->Current();I&&!Session->Multi()&&Liftable(*I))
    {
        const auto D=At-Grip(*I);
        if(Mode==EMode::Height||(FMath::Abs(D.X)<45&&FMath::Abs(D.Y)<13))return FCursorReply::Cursor(EMouseCursor::ResizeUpDown);
    }
    return FCursorReply::Cursor(Pick(At)?EMouseCursor::GrabHand:EMouseCursor::Default);
}
FReply SMillOrbit::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const auto K=E.GetKey();
    if(K==EKeys::Escape)
    {
        if(Mode==EMode::Idle)Session->Use(TEXT("Select"));
        Cancel();return FReply::Handled().ReleaseMouseCapture();
    }
    if(Mode!=EMode::Idle)return FReply::Handled();
    if(Session->InlineKey(K,E.IsControlDown(),E.IsShiftDown()))return FReply::Handled();
    if(K==EKeys::F)Fit();
    else if(K==EKeys::Delete)Session->Remove();
    else if(K==EKeys::R)Session->Rotate();
    else if(E.IsControlDown()&&K==EKeys::D)Session->Duplicate();
    else if(E.IsControlDown()&&K==EKeys::Z&&!E.IsShiftDown())Session->Undo();
    else if(E.IsControlDown()&&(K==EKeys::Y||K==EKeys::Z))Session->Redo();
    else return FReply::Unhandled();
    return FReply::Handled();
}
