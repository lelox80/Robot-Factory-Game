#include "SMillOrbit.h"
#include "MillShape.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace MillWire
{
using V=FVector2f;
using C=FLinearColor;
const C Night(FColor(16,26,34)), Ink(FColor(221,239,243)), Teal(FColor(109,230,212)),
    Gold(FColor(255,191,100)), Lilac(FColor(193,163,250)), Steel(FColor(141,185,217)),
    Coral(FColor(255,120,110)), Sky(FColor(116,215,253)), Dim(FColor(146,174,189));

struct FPen
{
    FSlateWindowElementList& Out;
    const FGeometry& G;
    int32 Layer;
    const FSlateBrush* Brush=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    FSlateResourceHandle Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Brush,{1,1},1.f);
    TSharedRef<FSlateFontMeasure> Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    FSlateFontInfo Regular=FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),9);
    FSlateFontInfo Bold=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10);
    void Rect(V A,V B,C Color) const
    {
        FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(B-A,FSlateLayoutTransform(A)),Brush,ESlateDrawEffect::None,Color);
    }
    void Path(TArray<V> P,C Color,float Weight=1.f,bool Dash=false) const
    {
        if(Dash) FSlateDrawElement::MakeDashedLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color,Weight,5);
        else FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color,true,Weight);
    }
    void Face(V A,V B,V D,V E,C Color) const
    {
        TArray<FSlateVertex> Vertices;
        Vertices.Reserve(4);
        for(V P:{A,B,D,E})
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),P,V(.5f,.5f),Color.ToFColor(true)));
        static const TArray<SlateIndex> Indices={0,1,2,0,2,3};
        FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Indices,nullptr,0,0);
    }
    void Label(V At,const FString& Text,C Color,bool Strong=false,bool Plate=true) const
    {
        const auto& Font=Strong?Bold:Regular;
        const V Extent(Metrics->Measure(Text,Font)),Pos=At-Extent*.5f;
        const V Margin(5,2);
        if(Plate)FSlateDrawElement::MakeBox(Out,Layer+2,G.ToPaintGeometry(Extent+Margin*2,FSlateLayoutTransform(Pos-Margin)),Brush,ESlateDrawEffect::None,Night.CopyWithNewOpacity(.94f));
        FSlateDrawElement::MakeText(Out,Layer+3,G.ToPaintGeometry(Extent,FSlateLayoutTransform(Pos)),Text,Font,ESlateDrawEffect::None,Color);
    }
};
}
int32 SMillOrbit::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Base,const FWidgetStyle&,bool) const
{
    using namespace MillWire;
    FPen Pen{Out,G,Base};
    Pen.Rect({0,0},Size,Night);
    if(Size.X<20||Size.Y<20)return Base;
    const auto& Plan=Session->Plan;
    const int32 Z=Session->Z;
    const auto Preview=Draft();
    FString Why;
    bool Valid=!Preview||Session->Check(*Preview,Why);
    const auto* Focus=Preview?&Preview.GetValue():Session->Current();
    const int32 Hover=bInside&&Mode==EMode::Idle&&!Preview&&!Session->Plotting()?Pick(Pointer):0;
    const int32 PlaneZ=WorkZ();
    auto P=[&](double X,double Y,double H){return Project({X,Y,H});};
    // Draw only the portion of the horizontal work plane that is on screen.
    FBox2D Area(ForceInit);
    for(const V Corner:{V(0,0),V(Size.X,0),V(0,Size.Y),Size})Area+=FVector2D(Plane(Corner,PlaneZ));
    double Step=Session->Grid;
    while(Step*Zoom*FMath::Sin(Pitch)<11)Step*=2;
    Pen.Layer+=1;
    auto Grid=[&](int32 Index)
    {
        return Index==0?C(FColor(53,88,96)):Index%5?C(FColor(26,41,51)):C(FColor(35,55,66));
    };
    for(int32 X=FMath::FloorToInt(Area.Min.X/Step);X<=FMath::CeilToInt(Area.Max.X/Step);++X)
        Pen.Path({P(X*Step,Area.Min.Y,PlaneZ),P(X*Step,Area.Max.Y,PlaneZ)},Grid(X));
    for(int32 Y=FMath::FloorToInt(Area.Min.Y/Step);Y<=FMath::CeilToInt(Area.Max.Y/Step);++Y)
        Pen.Path({P(Area.Min.X,Y*Step,PlaneZ),P(Area.Max.X,Y*Step,PlaneZ)},Grid(Y));

    auto Shape=[&](const FMillItem& I,bool DraftItem)
    {
        const bool Active=DraftItem||I.Z==Z;
        const bool Span=I.IsRoom()&&I.Z<Z&&I.Top()>Z;
        if(!Active&&bSolo&&!Span)return;
        if(!Active&&!I.bMounted&&!I.IsRoom()&&!I.IsOpening()&&I.Kind!=TEXT("Deck")&&I.Kind!=TEXT("Shaft")&&I.Kind!=TEXT("Stair")&&I.Kind!=TEXT("DuctRun"))return;
        const bool Selected=Session->Marked(I.Id);
        if(!DraftItem&&Preview&&Selected)return;
        const bool Hot=I.Id&&I.Id==Hover;
        const bool Shaft=I.Kind==TEXT("Shaft"),Stair=I.Kind==TEXT("Stair"),Deck=I.Kind==TEXT("Deck");
        const int32 Bottom=I.Kind==TEXT("Window")?I.Z+100:Deck?I.Z-20:Span&&bSolo?Z:I.BaseZ();
        const int32 Top=Deck?I.Z:I.Top();
        const V A=P(I.X,I.Y,Bottom),B=P(I.Right(),I.Y,Bottom),D=P(I.Right(),I.Bottom(),Bottom),E=P(I.X,I.Bottom(),Bottom);
        const V U(0,(Top-Bottom)*Zoom*FMath::Cos(Pitch));
        FBox2f Bounds(ForceInit);
        for(auto Pt:{A,B,D,E}){Bounds+=Pt;Bounds+=Pt-U;}
        if(Bounds.Max.X<-120||Bounds.Max.Y<-100||Bounds.Min.X>Size.X+120||Bounds.Min.Y>Size.Y+100)return;
        C Color=I.IsRoom()?Teal:I.IsOpening()?Gold:Shaft?Coral:Stair||Deck?Lilac:
            I.Kind==TEXT("Start")?C(FColor(156,248,158)):I.Kind==TEXT("Belt")||I.Kind==TEXT("Vent")||I.Kind==TEXT("DuctRun")?Sky:Steel;
        if(Selected)Color=Gold;
        else if(Hot)Color=Ink;
        if(DraftItem)Color=Valid?Teal:Coral;
        const float Alpha=Active?1.f:Span?.74f:I.IsRoom()?.47f:.36f;
        const float Width=DraftItem||Selected||Hot?2.f:Active?1.45f:1.f;
        const C Wire=Color.CopyWithNewOpacity(Alpha);
        const C Side=Color.CopyWithNewOpacity(Alpha*(I.IsRoom()?.64f:.82f));
        const V Mid=(A+D)*.5f;
        if(I.IsOpening())
        {
            if(I.Kind==TEXT("Window")&&!Selected&&!DraftItem)Color=Sky;
            Pen.Face(A,D,D-U,A-U,Color.CopyWithNewOpacity(.24f*Alpha));
            Pen.Path({A,A-U,D-U,D,A},Color.CopyWithNewOpacity(Alpha),Active?2.3f:1.6f);
            if(Active)
            {
                Pen.Path({A-U*.5f,D-U*.5f},Color,.9f,true);
                const auto Center=Mid-U*.5f;
                Pen.Rect(Center-V(3,3),Center+V(3,3),Color);
            }
            return;
        }
        if(Stair)
        {
            const V Ends[]={A,B,D,E};
            const V L=Ends[I.Turn],R=Ends[(I.Turn+3)%4];
            const V Run=Ends[(I.Turn+1)%4]-L;
            const V Slope=Run*(1.f-150.f/(I.Turn%2?I.D:I.W))-U;
            Pen.Face(L,R,R+Slope,L+Slope,Color.CopyWithNewOpacity(.17f*Alpha));
            Pen.Path({L,R,R+Slope,R+Run-U,L+Run-U,L+Slope,L},Wire,Width);
            int32 Steps=FMath::Clamp(FMath::FloorToInt(Slope.Size()/6),2,22);
            for(int32 N=1;N<=Steps;++N)
            {
                const auto Shift=Slope*(float(N)/Steps);Pen.Path({L+Shift,R+Shift},Side);
            }
            return;
        }
        const float Wash=I.IsRoom()?(Selected?.12f:.08f):.22f;
        TArray<V> BasePoints;
        BasePoints.Reserve(I.Sides()+1);
        for(int N=0;N<=I.Sides();++N)
        {
            const auto Q=I.Corner(N);
            BasePoints.Add(P(Q.X,Q.Y,Bottom));
        }
        auto Outline=[&](V Shift,C Tint,float Weight,bool Dash)
        {
            auto Path=BasePoints;
            for(auto& Pt:Path)Pt-=Shift;
            Pen.Path(MoveTemp(Path),Tint,Weight,Dash);
        };
        const auto Tris=I.Polygon()?MillShape::Triangles(I):TArray<FIntVector>();
        auto Fill=[&](V Shift,C Tint)
        {
            if(!I.Polygon())Pen.Face(A-Shift,B-Shift,D-Shift,E-Shift,Tint);
            for(const auto& T:Tris)
                Pen.Face(BasePoints[T.X]-Shift,BasePoints[T.Y]-Shift,BasePoints[T.Z]-Shift,BasePoints[T.Z]-Shift,Tint);
        };
        if(!Span)Fill(V::ZeroVector,Color.CopyWithNewOpacity(Wash*Alpha));
        Outline(V::ZeroVector,Wire,Width,Span);
        for(int N=0;N<I.Sides();++N)
        {
            const V Start=BasePoints[N],End=BasePoints[N+1];
            if(Active&&U.Y>2&&(End.X>Start.X))
                Pen.Face(Start,End,End-U,Start-U,Color.CopyWithNewOpacity(I.IsRoom()?.038f:.15f));
            Pen.Path({Start,Start-U},Side,Width,Shaft);
        }
        if(!I.IsRoom()||Selected||DraftItem)
            Fill(U,Color.CopyWithNewOpacity(I.IsRoom()?.048f:.21f*Alpha));
        Outline(U,Wire,Width,DraftItem);
        if(I.IsRoom())
        {
            if(Span&&!bSolo)
            {
                const V Level(0,(Z-I.Z)*Zoom*FMath::Cos(Pitch));
                Outline(Level,Teal,1.3f,true);
            }
            if(!(Focus&&Focus->bMounted)&&(Active||Span)&&Bounds.GetSize().X>78&&Zoom*FMath::Min(I.W,I.D)>62)
            {
                const auto Centre=MillShape::Label(I);
                const V L=P(Centre.X,Centre.Y,Z);
                Pen.Label(L,Span?TEXT("OPEN BELOW"):I.Name,Selected?Gold:Ink,true);
            }
        }
        if(I.Kind==TEXT("Ladder"))
        {
            const V L=BasePoints[(I.Turn+1)%4],R=BasePoints[(I.Turn+2)%4];
            const int N=FMath::Clamp(FMath::RoundToInt(I.H/30.),2,32);
            for(int J=0;J<N;++J)
            {
                const auto Rise=U*((J+.5f)/N);
                Pen.Path({L-Rise,R-Rise},Wire,1.3f);
            }
        }
        if(I.bMounted)
        {
            const V L=BasePoints[I.Turn],R=BasePoints[(I.Turn+3)%4];
            const C Accent=!Valid&&DraftItem?Coral:I.Kind==TEXT("Vent")?Sky:Teal;
            Pen.Face(L,R,R-U,L-U,Accent.CopyWithNewOpacity(.24f*Alpha));
            Pen.Path({L,R,R-U,L-U,L},Accent.CopyWithNewOpacity(Alpha),2.6f);
            if(Active&&(Selected||DraftItem||Hot))
            {
                for(const auto Corner:{L,R,L-U,R-U})Pen.Rect(Corner-V(3,3),Corner+V(3,3),Accent);
                if(Valid)Pen.Label((L+R-U)*.5f,I.Kind==TEXT("Vent")?TEXT("CUT"):TEXT("SNAP"),Accent,true);
            }
        }
        if(Shaft)
        {
            Pen.Path({A-U,D-U},Wire);Pen.Path({B-U,E-U},Wire);
        }
        if(I.Kind==TEXT("Start"))
        {
            const auto Axis=P(I.X+100*FMath::Cos(I.Turn*HALF_PI),I.Y+100*FMath::Sin(I.Turn*HALF_PI),Z)-A;
            const auto Dir=Axis.GetSafeNormal(),Across=V(-Dir.Y,Dir.X);
            Pen.Path({Mid-U*.5f+Across*5,Mid-U*.5f+Dir*13,Mid-U*.5f-Across*5},Ink,2);
        }
    };
    // X-ray context, then the editable level. Do not iterate over every level per object.
    for(int Pass=0;Pass<4;++Pass)
    {
        Pen.Layer+=4;
        for(const auto& I:Plan.Items)if((I.Z!=Z?0:I.IsRoom()?1:I.IsOpening()?3:2)==Pass)Shape(I,false);
    }
    Pen.Layer+=4;
    if(Preview)
    {
        if(Session->Multi()&&Session->Current())for(const auto& I:Plan.Items)
        {
            if(I.Id==Preview->Id||!Session->Marked(I.Id))continue;
            auto Moving=I;
            Moving.X+=Preview->X-Session->Current()->X;
            Moving.Y+=Preview->Y-Session->Current()->Y;
            Shape(Moving,true);
        }
        Shape(*Preview,true);
    }
    if(Session->Plotting())
    {
        const auto Point=Snap(Pointer);
        if(Session->Tool==TEXT("Polygon"))
        {
            TArray<V> Line;
            for(auto Q:Session->Sketch)
            {
                const V Pt=P(Q.X,Q.Y,Z);
                Pen.Rect(Pt-V(4,4),Pt+V(4,4),Line.IsEmpty()?Gold:Teal);
                Line.Add(Pt);
            }
            if(bInside)
            {
                const V Pt=P(Point.X,Point.Y,Z);
                Pen.Rect(Pt-V(3,3),Pt+V(3,3),Ink);
                if(Line.Num()>=2)Pen.Path({Pt,Line[0]},Gold,1.3f,true);
                Line.Add(Pt);
            }
            if(Line.Num()>1)Pen.Path(MoveTemp(Line),Teal,2);
        }
        else
        {
            const auto Node=Session->Node(Point);
            const V End=P(Node.X,Node.Y,Node.Z);
            if(Session->RouteStart)
            {
                const auto Start=Session->RouteStart.GetValue();
                const V Anchor=P(Start.X,Start.Y,Start.Z);
                Pen.Rect(Anchor-V(5,5),Anchor+V(5,5),Gold);
                if(bInside&&Node!=Start)
                {
                    TArray<FMillItem> Runs;
                    Valid=Session->RoutePreview(Point,Runs,Why);
                    if(Valid)for(const auto& Run:Runs)Shape(Run,true);
                    else Pen.Path({Anchor,End},Coral,2,true);
                }
            }
            if(bInside)Pen.Rect(End-V(4,4),End+V(4,4),Valid?Sky:Coral);
        }
    }
    const auto* Chosen=Focus;
    Pen.Layer+=4;
    if(Chosen&&!Session->Multi()&&(Chosen->IsRoom()||Chosen->Kind==TEXT("Shaft")||(Chosen->bMounted&&Chosen->Kind==TEXT("Vent"))))
    {
        const auto& I=*Chosen;
        const V Knob=Grip(I);
        const auto Centre=MillShape::Label(I);
        const V Foot=P(Centre.X,Centre.Y,I.Z),Corner=P(I.Right(),I.Bottom(),I.Z);
        const C Mark=Valid?Gold:Coral;
        Pen.Path({Foot,Knob},Mark,1.3f,true);
        if(!I.bMounted&&!I.Polygon())Pen.Rect(Corner-V(4,4),Corner+V(4,4),Mark);
        Pen.Layer+=2;
        Pen.Rect(Knob-V(45,12),Knob+V(45,12),Night);
        Pen.Path({Knob+V(-45,-12),Knob+V(45,-12),Knob+V(45,12),Knob+V(-45,12),Knob+V(-45,-12)},Mark,1.5f);
        Pen.Path({Knob+V(-37,-3),Knob+V(-34,-6),Knob+V(-31,-3)},Mark,1.4f);
        Pen.Path({Knob+V(-37,3),Knob+V(-34,6),Knob+V(-31,3)},Mark,1.4f);
        const FString Height=I.bMounted?FString::Printf(TEXT("Sill %.2f m"),I.Lift*.01):FString::Printf(TEXT("H %.2f m"),I.H*.01);
        Pen.Label(Knob+V(5,0),Height,Mark,true,false);
    }
    Pen.Layer+=5;
    const auto Origin=V(44,45);
    for(int32 N=0;N<3;++N)
    {
        const V Axis=Project(Pivot+(N==0?FVector(1,0,0):N==1?FVector(0,1,0):FVector(0,0,1))*24./Zoom)-Project(Pivot);
        const C Col=N==0?Coral:N==1?Teal:Sky;
        Pen.Path({Origin,Origin+Axis},Col,2);
        Pen.Label(Origin+Axis+Axis.GetSafeNormal()*9,N==0?TEXT("X"):N==1?TEXT("Y"):TEXT("Z"),Col,false,false);
    }
    if(Size.X>340)
    {
        Pen.Label(V(Size.X-84,22),FString::Printf(TEXT("3D    /    Z  %.2f m"),PlaneZ*.01),Teal,true);
        const FString Tip=!Valid?Why:Session->Plotting()?Session->Message:Preview&&Preview->CanMount()&&!Preview->bMounted?
            (bFree?TEXT("Free placement   /   No wall cut"):TEXT("Free placement   /   Point at a wall to snap")):
            Preview&&Preview->bMounted?
            (Preview->Kind==TEXT("Vent")?TEXT("Wall cut   /   Linked opening      Shift   Free placement"):
             TEXT("Wall snap   /   Ladder      Shift   Free placement")):Preview?FString::Printf(TEXT("%s    /    %.2f x %.2f x %.2f m"),*Preview->Name,
            Preview->W*.01,Preview->D*.01,Preview->H*.01):Hover?Session->Plan.Find(Hover)->Name:
            Size.X>530?TEXT("Right drag   Orbit       Middle drag   Pan       Wheel   Zoom       Tab   Plan"):TEXT("Right drag   Orbit     Tab   Plan");
        Pen.Label(V(Size.X*.5f,Size.Y-21),Tip,Valid?(Hover?Ink:Dim):Coral);
    }
    return Pen.Layer+4;
}
