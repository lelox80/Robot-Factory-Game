#include "FloodSense.h"
#include "FactoryGame.h"
#include "WorkshopSwim.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "FloodHall.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

// Final viewport pixels, as on the Factory Opening reticle. The small segmented
// air reserve fades away once the player is breathing freely again.
class SSubmersion final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SSubmersion) {} SLATE_END_ARGS()
    void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
    FVector2D ComputeDesiredSize(float) const override { return {}; }
    double Depth=0.,Air=1.,Clock=0.,Dark=0.,Splash=0.;
    bool Sight=false,ShowAir=false;
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const double W=G.GetLocalSize().X,H=G.GetLocalSize().Y,X=W*.5,Y=H*.5;
        const FLinearColor Paper(.94f,.904f,.81f),Ink(.007f,.009f,.009f);
        const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
        auto Geo=[&](double A,double B,double C,double D){
            return G.ToPaintGeometry(FVector2f(C,D),FSlateLayoutTransform(FVector2f(A,B)));
        };
        auto Box=[&](int L,double A,double B,double C,double D,FLinearColor Color,double Alpha){
            Color.A=Alpha;
            FSlateDrawElement::MakeBox(Out,Layer+L,Geo(A,B,C,D),Brush,ESlateDrawEffect::None,Color);
        };
        if (Depth>0.)
        {
            Box(0,0,0,W,H,{.062f,.059f,.018f},.081*Depth);
            for (int I=0;I<12;++I)
            {
                const double Rim=H*(.008+.015*I);
                Box(0,0,H-Rim,W,Rim,{0,.006f,.009f},.055*Depth);
                Box(0,0,0,W,Rim,{0,.024f,.025f},.032*Depth);
            }
        }
        if (Splash>0.) Box(1,0,0,W,H,{.103f,.11f,.046f},.26*Splash);
        if (Sight)
        {
            Box(1,X-3,Y-2,6,4,Ink,.60);
            Box(1,X-2,Y-3,4,6,Ink,.60);
            Box(2,X-2,Y-1,4,2,Paper,.94);
            Box(2,X-1,Y-2,2,4,Paper,.94);
        }
        auto Text=[&](double Px,double Py,const TCHAR* Caption,FLinearColor Color,int Size){
            FSlateDrawElement::MakeText(Out,Layer+5,Geo(Px,Py,240,34),FString(Caption),
                FCoreStyle::GetDefaultFontStyle("Bold",Size),ESlateDrawEffect::None,Color);
        };
        if (ShowAir && Dark==0.)
        {
            const FLinearColor Tint=Air<.26?FLinearColor(.94f,.45f,.13f):FLinearColor(.48f,.86f,.79f);
            Box(1,X-97,H-92,194,26,Ink,.73);
            Text(X-88,H-87,TEXT("AIR"),Tint,9);
            for (int I=0;I<18;++I) Box(2,X-57+I*8,H-82,6,6,Tint,Air*18>I?.94:.14);
        }
        if (Dark>0.)
        {
            Box(3,0,0,W,H,Ink,Factory::Smooth(Dark,0.,.9));
            if (Dark>=1.) Text(X-86,Y-14,TEXT("R    Return to landing"),Paper,12);
        }
        return Layer+5;
    }
};

namespace
{
const FVector Receiver(-5530,3125,-185);
APointLight* WetLight(FFactoryGame& Game,FVector P,FLinearColor Color,double Radius)
{
    auto* A=Game.World->SpawnActor<APointLight>(P,FRotator::ZeroRotator);
    A->Tags.Add("WorkshopSystemFixture");
    auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->bUseInverseSquaredFalloff=false;
    L->SetAttenuationRadius(Radius);
    L->SetLightColor(Color);
    L->SetIntensity(0);
    return A;
}
}

void FFloodSense::Setup(FFactoryGame& Game)
{
    G=&Game;
    LoadKit();
    if (Game.World->GetGameViewport() && FApp::CanEverRender())
    {
        auto Lens=[&](const TCHAR* Name)->UMaterialInstanceDynamic*{
            auto* Base=Game.Asset<UMaterialInterface>(Name);
            return Base?UMaterialInstanceDynamic::Create(Base,Game.Camera):nullptr;
        };
        WaterLens.Reset(Lens(TEXT("/Game/Lens/M_Submerged")));
        Vision.Reset(Lens(TEXT("/Game/Lens/M_WetVision")));
        Overlay=SNew(SSubmersion);
        Game.World->GetGameViewport()->AddViewportWidgetContent(Overlay.ToSharedRef(),2);
    }
    ReturnLight=WetLight(Game,Receiver,{.20f,.9f,.89f},517);
    MachineLight=WetLight(Game,Receiver+FVector(0,97,15),{1.f,.31f,.08f},353);
    // An abandoned acoustic inspection head in its service cradle. The face is
    // dark until something in the flooded line answers the operator's pulse.
    const FLinearColor Iron(.055f,.065f,.06f),Blue(.14f,.22f,.19f),Enamel(.46f,.41f,.30f),Ink(.009f,.013f,.012f);
    FLabParts Rack;
    Rack.Init(Game,Receiver,{});
    Rack.Box({0,-36,-8},{188,14,227},Iron);
    Rack.Box({0,-24,-8},{137,10,186},Ink);
    Rack.Box({0,0,-80},{144,59,39},Blue);
    Rack.Box({0,0,-49},{33,26,35},Iron);
    for (double S:{-1.,1.})
    {
        Rack.Box({S*81,-19,-10},{12,32,220},Enamel);
        Rack.Rod({S*63,14,-93},{S*63,14,91},3,Iron);
        Rack.Rod({S*47,8,-70},{S*27,-10,-16},6,Ink);
        Rack.Box({S*44,18,-75},{18,32,25},Iron);
    }
    Lab::Box(Game,Receiver+FVector(0,-29,-7),{187,9,229},{},nullptr,true);
    Head.Init(Game,Receiver,{});
    Head.Box({0,0,0},{82,51,60},Blue);
    Head.Box({0,21,0},{74,17,50},Enamel);
    Head.Box({0,30,4},{62,6,23},Ink);
    Head.Box({0,34,4},{28,4,15},Iron);
    Head.Box({0,36,4},{21,2,8},{.83f,.18f,.035f});
    for (double S:{-1.,1.}) Head.Box({S*43,0,0},{9,28,25},Iron);
    Reset();
}

void FFloodSense::Shutdown()
{
    StopKit();
    if (G && IsValid(G->Camera))
    {
        if (WaterLens.Get()) G->Camera->RemoveBlendable(WaterLens.Get());
        if (Vision.Get()) G->Camera->RemoveBlendable(Vision.Get());
    }
    if (Speaker.IsValid()) Speaker->Stop();
    if (Overlay && G && IsValid(G->World) && G->World->GetGameViewport())
        G->World->GetGameViewport()->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Overlay.Reset();
    G=nullptr;
}

void FFloodSense::Reset()
{
    StopKit();
    if (G && IsValid(G->Camera))
    {
        if (WaterLens.Get()) G->Camera->RemoveBlendable(WaterLens.Get());
        if (Vision.Get()) G->Camera->RemoveBlendable(Vision.Get());
    }
    VisionActive=HitWater=WasClimbing=false;
    Submersion=NextBeat=NextStroke=NextBreath=Thump=Rinse=Dry=0.;
    Impact=Tunnel=Runoff=LastBreath=0.;
    Beats=Inhales=Strokes=Clutches=Played=0;
    if (Overlay) Overlay->Depth=Overlay->Dark=Overlay->Splash=0.;
    Pings=Replies=0;
    PulseAge=ReplyAge=ReplySound=PingSound=10.;
    NearMachine=Lit=WasUnder=SeenReturn=false;
    Alarm=0.;
    if (ReturnLight.IsValid()) ReturnLight->GetLightComponent()->SetIntensity(0);
    if (MachineLight.IsValid()) MachineLight->GetLightComponent()->SetIntensity(0);
    Head.Move(Receiver,FRotator(0,41,33));
}

void FFloodSense::Sonar(double Dt,const FWorkshopSwim& Swim)
{
    PulseAge+=Dt;
    ReplyAge+=Dt;
    const FVector P=G->Camera->GetComponentLocation();
    const double X=-3330.-P.X;
    if (Swim.Under() && !Swim.Drowned() && !G->bOpen && G->Hit(EKeys::RightMouseButton) && PulseAge>=1.75)
    {
        ++Pings;
        PulseAge=PingSound=0.;
        NearMachine=X>1700. && X<2430.;
        SeenReturn=false;
        // A chain of inspection transducers sits at each submerged lip.
        // Look back and the return travels toward the previous opening.
        struct FBeacon {double X,Y,Z;};
        constexpr FBeacon Gates[]={{585,0,-165},{1060,0,-405},{1750,0,-352},
            {2385,190,-391},{3295,190,-352},{3930,0,-165}};
        const bool Reverse=G->Forward.X>0;
        double Best=1.e7;
        for (const auto& B:Gates)
        {
            const double Gap=(B.X-X)*(Reverse?-1.:1.);
            if (Gap>30 && Gap<Best) { Best=Gap; Bounce={-3330.-B.X,3555.+B.Y,B.Z}; }
        }
        if (Best==1.e7) Bounce=P+G->Forward*68.;
        Delay=.12+FMath::Min(.65,FVector::Dist(P,Bounce)/1580.);
        ReturnLight->SetActorLocation(Bounce);
    }
    if (!SeenReturn && Pings>0 && PulseAge>=Delay)
    {
        SeenReturn=true;
        ++Replies;
        ReplyAge=0.;
        if (auto* A=G->Sounds.FindRef("Relay"))
            UGameplayStatics::PlaySoundAtLocation(G->World,A,Bounce,.22f,.55f);
    }
    if (NearMachine && SeenReturn && ReplyAge>=.45 && !Lit)
    {
        Lit=true;
        ReplySound=0.;
        if (auto* A=G->Sounds.FindRef("Metall_Gehen_2"))
            UGameplayStatics::PlaySoundAtLocation(G->World,A,Receiver,.40f,.54f);
    }
    Alarm=FMath::FInterpConstantTo(Alarm,Lit?1.:0.,Dt,1.9);
    if (Lit)
    {
        const FRotator Track=(P-Receiver).Rotation();
        Head.Move(Receiver,FRotator(0,FMath::Lerp(41.,FMath::Clamp(Track.Yaw-90.,-62.,62.),Alarm),FMath::Lerp(33.,FMath::Clamp(Track.Pitch,-32.,30.),Alarm)));
    }
    const double Echo=Factory::Smooth(ReplyAge,0.,.12)*(1.-Factory::Smooth(ReplyAge,.27,2.1));
    ReturnLight->GetLightComponent()->SetIntensity(24.*Echo);
    MachineLight->GetLightComponent()->SetIntensity(Alarm*(2.5+6.*FMath::Exp(-ReplyAge*.68)));
}

void FFloodSense::Tick(double Dt,const FWorkshopSwim& Swim,bool Sight,double Black,bool LampOn)
{
    if (!G) return;
    Time+=Dt;
    const bool Under=Swim.Under();
    const bool Wet=Swim.Active();
    if (Wet || Dry>0 || Lit || PulseAge<3.) Sonar(Dt,Swim);
    Events(Dt,Swim);
    if (Under && WaterLens.Get()) WaterLens->SetScalarParameterValue(TEXT("LampOn"),LampOn?1.f:0.f);
    if (Vision.Get())
    {
        const bool Show=Runoff>0. || Tunnel>.001;
        if (Show)
        {
            Vision->SetScalarParameterValue(TEXT("Runoff"),Runoff);
            Vision->SetScalarParameterValue(TEXT("Narrow"),FMath::Min(1.,Tunnel*(1.+.054*Thump)));
        }
        if (Show && !VisionActive) G->Camera->AddOrUpdateBlendable(Vision.Get(),1.f);
        if (!Show && VisionActive) G->Camera->RemoveBlendable(Vision.Get());
        VisionActive=Show;
    }
    if (Under!=WasUnder)
    {
        if (WaterLens.Get())
        {
            if (Under) G->Camera->AddOrUpdateBlendable(WaterLens.Get(),1.f);
            else G->Camera->RemoveBlendable(WaterLens.Get());
        }
        Wash=1.;
        WasUnder=Under;
        if (Overlay) Overlay->Splash=1.;
    }
    Dry=Wet && !Swim.Drowned()?1.2:FMath::Max(0.,Dry-Dt*2.);
    Sound(Dt,Under,Swim.Speed());
    if (Overlay)
    {
        Overlay->Sight=Sight;
        Overlay->Clock=Time;
        Overlay->Air=Swim.Air();
        Overlay->ShowAir=(Wet || Swim.Air()<.999) && !G->bOpen;
        Overlay->Depth=FMath::FInterpConstantTo(Overlay->Depth,Under?1.:0.,Dt,6.);
        Overlay->Dark=Black;
        Overlay->Splash=FMath::Max(0.,Overlay->Splash-Dt*2.7);
        Overlay->Invalidate(EInvalidateWidgetReason::Paint);
    }
}
