#include "OpeningHUD.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

class SOpeningPrompt final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SOpeningPrompt) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        SetCanTick(false);
        Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Kits/LastBus/T_Notice.T_Notice")));
        if (Sheet.IsValid()) Slip.SetResourceObject(Sheet.Get());
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(1,1); }
    FOperatingPanel OperatorPanel;
    FString Key, Label;
    bool Reading=false, Sight=false;
    FSlateBrush Slip;
    TStrongObjectPtr<UTexture2D> Sheet;
    double Alpha=0, Reserve=1, StaminaAlpha=0, Hold=-1;
    int Health=100;

    void Update(const FString& Hint, double Fraction, double Energy, int Life, double Dt, bool Hidden)
    {
        if (Hidden)
        {
            Alpha=StaminaAlpha=0;
            Health=100;
            Label.Reset();
        }
        else
        {
            if (!Hint.IsEmpty())
            {
                FString NewKey,NewLabel;
                if (!Hint.Split(TEXT("   "),&NewKey,&NewLabel) ||
                    (NewKey!="L" && NewKey!="E" && NewKey!="R" && NewKey!="LMB" && NewKey!="RMB"))
                {
                    NewKey.Reset();
                    if (Hint==TEXT("E")) { NewKey=Hint; NewLabel=TEXT("Pick up"); }
                    else if (Hint==TEXT("RMB")) { NewKey=Hint; NewLabel=TEXT("Aim"); }
                    else if (Hint==TEXT("LMB")) { NewKey=Hint; NewLabel=TEXT("Throw"); }
                    else NewLabel=Hint;
                }
                if (NewLabel!=Label) Alpha=0;
                Key=NewKey; Label=NewLabel;
            }
            Alpha=FMath::FInterpConstantTo(Alpha,Hint.IsEmpty()?0.:1.,Dt,9.);
            StaminaAlpha=FMath::FInterpConstantTo(StaminaAlpha,Energy<.998?1.:0.,Dt,Energy<.998?7.:1.8);
            Reserve=FMath::Clamp(Energy,0.,1.);
            Health=Life;
            Hold=Fraction;
        }
        Invalidate(EInvalidateWidgetReason::Paint);
    }

    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
                  FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2D Size=G.GetLocalSize();
        const double Scale=FMath::Clamp(FMath::Min(Size.X/1280.,Size.Y/800.),.75,2.);
        const double W=Size.X/Scale,H=Size.Y/Scale;
        const FLinearColor Paper(.94f,.904f,.81f), Ink(.007f,.009f,.009f), Copper(.94f,.55f,.19f);
        const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
        auto Geo=[&](double X,double Y,double Width,double Height){
            return G.ToPaintGeometry(FVector2f(Width*Scale,Height*Scale),
                FSlateLayoutTransform(FVector2f(X*Scale,Y*Scale)));
        };
        auto Box=[&](int L,double X,double Y,double B,double D,FLinearColor C,double Opacity){
            if(B<=0 || D<=0 || Opacity<=0) return;
            C.A=Opacity;
            FSlateDrawElement::MakeBox(Out,Layer+L,Geo(X,Y,B,D),Brush,ESlateDrawEffect::None,C);
        };
        if (OperatorPanel.Visible)
        {
            const auto& O=OperatorPanel;
            const double X=FMath::RoundToDouble(W-276),Y=FMath::RoundToDouble(H-203);
            const FLinearColor Signal=O.Blocked?FLinearColor(1.f,.31f,.16f):O.NearLoad?FLinearColor(.32f,.96f,.71f):Copper;
            auto Print=[&](double Dx,double Dy,const FString& Line,const FLinearColor& Tint,int Pt=12)
            {
                auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(9,FMath::RoundToInt(Pt*Scale)));
                FSlateDrawElement::MakeText(Out,Layer+4,Geo(X+Dx,Y+Dy,252.,24.),Line,Font,ESlateDrawEffect::None,Tint);
            };
            // The state remains visible even if the hook is off screen.
            const FLinearColor State=O.Cargo?FLinearColor(1.f,.57f,.14f):FLinearColor(.13f,.23f,.27f);
            Box(1,X,Y-37,252,33,State,.99);
            const FLinearColor Type=O.Cargo?Ink:Paper;
            Box(2,X+12,Y-28,15,15,Type,1.);
            if (!O.Cargo) Box(3,X+14,Y-26,11,11,State,1.);
            Print(35,-30,O.S4?TEXT("LOAD ATTACHED   /   S4"):O.Cargo?TEXT("LOAD ATTACHED   /   CRATE"):TEXT("HOOK EMPTY"),Type,12);
            Box(1,X,Y,252,174,Ink,.92);
            Box(2,X,Y,3,174,Signal,1.);
            Print(14,9,TEXT("08    /    MANUAL"),Paper);
            Print(163,9,FString::Printf(TEXT("Z   %04.1f m"),O.Height),Signal);
            Box(2,X+14,Y+31,224,1,Paper,.25);
            // Plan view, aligned to the forward-facing cab (-Y), not camera rotation.
            // Reticle stays on the trolley. The marker is the load or the return ledge.
            const double R=FMath::Max(4.,FMath::Max(FMath::Abs(O.X),FMath::Abs(O.Y)));
            const double Tx=FMath::RoundToDouble(46.+27.*O.X/R),Ty=FMath::RoundToDouble(71.+27.*O.Y/R);
            Box(2,X+15,Y+40,62,62,Paper,.055);
            Box(2,X+46,Y+40,1,62,Paper,.25);
            Box(2,X+15,Y+71,62,1,Paper,.25);
            Box(2,X+42,Y+71,9,1,Paper,.88);
            Box(2,X+46,Y+67,1,9,Paper,.88);
            Box(3,X+Tx-3,Y+Ty-3,7,7,Signal,.98);
            Print(91,40,O.Freight?TEXT("DROP   /   BAY"):O.Locked?TEXT("EXIT   /   S4 DOCK"):TEXT("TARGET   /   S4"),Paper,11);
            Print(91,62,FString::Printf(TEXT("%s   %.1f m     %s   %.1f m"),O.X<0?TEXT("A"):TEXT("D"),
                FMath::Abs(O.X),O.Y<0?TEXT("W"):TEXT("S"),FMath::Abs(O.Y)),Signal,11);
            Print(91,83,O.Subject,Paper,10);
            Box(2,X+14,Y+110,224,1,Paper,.25);
            Print(14,117,TEXT("WASD    Travel      Shift    Fine"),Paper,11);
            Print(14,134,TEXT("Space    Raise      Ctrl    Lower"),Paper,11);
            Print(14,151,!O.NearLoad?TEXT("Mouse    Look         E    Step back"):O.Cargo?TEXT("LMB    Release       E    Step back"):TEXT("LMB    Grip             E    Step back"),Signal,11);
            return Layer+4;
        }
        if (Reading && Sheet.IsValid())
        {
            const double Height=FMath::Min(H*.81,W*1.04), Width=Height*5./6.;
            const double X=(W-Width)*.5, Y=(H-Height)*.41;
            Box(1,0,0,W,H,Ink,.60);
            Box(2,X+6,Y+7,Width,Height,Ink,.51);
            FSlateDrawElement::MakeBox(Out,Layer+3,Geo(X,Y,Width,Height),&Slip,ESlateDrawEffect::None,FLinearColor::White);
            auto Face=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(14.*Scale));
            FSlateDrawElement::MakeText(Out,Layer+4,Geo(W*.5-53,Y+Height+13,200,30),
                FString(TEXT("E    Put down")),Face,ESlateDrawEffect::None,Paper);
            return Layer+4;
        }
        if (Sight)
        {
            // Centre on the final viewport, unaffected by camera lean, scene resolution or TAA.
            const double X=W*.5, Y=H*.5;
            Box(1,X-3,Y-2,6,4,Ink,.60);
            Box(1,X-2,Y-3,4,6,Ink,.60);
            Box(2,X-2,Y-1,4,2,Paper,.94);
            Box(2,X-1,Y-2,2,4,Paper,.94);
        }
        if (Alpha>0 && !Label.IsEmpty())
        {
            auto Face=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(13.*Scale));
            auto Heavy=FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(11.*Scale));
            auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const FVector2D TextSize=FVector2D(Measure->Measure(Label,Face))/Scale;
            const FVector2D KeySize=FVector2D(Measure->Measure(Key,Heavy))/Scale;
            const double KeyWidth=Key.IsEmpty()?0.:FMath::Max(26.,KeySize.X+14.);
            const double Span=TextSize.X+(KeyWidth>0 ? KeyWidth+12:0);
            const double X=(W-Span)*.5, Y=H*.72+(1-Alpha)*4.;
            auto Text=[&](const FString& S,const FSlateFontInfo& Font,FVector2D Dim,double Left,FLinearColor Colour){
                Colour.A=Alpha;
                FSlateDrawElement::MakeText(Out,Layer+4,Geo(Left,Y-Dim.Y*.5,Dim.X+2,Dim.Y+1),
                    S,Font,ESlateDrawEffect::None,Colour);
            };
            // Feather both ends. No opaque panel between the player and the scene.
            Box(1,X-10,Y-21,Span+20,42,Ink,.69*Alpha);
            for(int I=0;I<16;++I)
            {
                const double A=.69*Alpha*(1.-I/16.);
                Box(1,X-12-2*I,Y-21,2,42,Ink,A);
                Box(1,X+Span+10+2*I,Y-21,2,42,Ink,A);
            }
            if (KeyWidth>0)
            {
                Box(2,X,Y-12,KeyWidth,24,Paper,Alpha);
                Text(Key,Heavy,KeySize,X+(KeyWidth-KeySize.X)*.5,Ink);
                if(Hold>=0)
                {
                    Box(2,X,Y+17,Span,2,Paper,.23*Alpha);
                    Box(3,X,Y+17,Span*Hold,2,Copper,Alpha);
                }
            }
            Text(Label,Face,TextSize,X+Span-TextSize.X,Paper);
        }
        if (StaminaAlpha>0 || (Health>0 && Health<100))
        {
            const double X=W*.056,Y=H*.914;
            if (Health>0 && Health<100)
            {
                const FLinearColor Blood=Health<=25?FLinearColor(.97f,.16f,.08f):Paper;
                Box(1,X,Y-5,12,4,Blood,.92);Box(1,X+4,Y-9,4,12,Blood,.92);
                for(int I=0;I<5;++I)
                {
                    Box(1,X+22+I*25,Y-5,22,4,Ink,.8);
                    Box(2,X+22+I*25,Y-5,22*FMath::Clamp(Health/20.-I,0.,1.),4,Blood,.95);
                }
            }
            Box(1,X,Y+10,144,3,Ink,StaminaAlpha*.72);
            Box(2,X,Y+10,144*Reserve,3,Reserve<.2?Copper:Paper,StaminaAlpha*.88);
        }
        return Layer+4;
    }
};

FOpeningHUD::~FOpeningHUD()
{
    if (Viewport.IsValid() && Prompt.IsValid() && FSlateApplication::IsInitialized())
        Viewport->RemoveViewportWidgetContent(Prompt.ToSharedRef());
}
void FOpeningHUD::Attach(UWorld* World)
{
    Viewport=World->GetGameViewport();
    if (Viewport.IsValid() && FApp::CanEverRender() && FSlateApplication::IsInitialized())
    {
        Prompt=SNew(SOpeningPrompt);
        Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),15);
    }
}
void FOpeningHUD::CraneReadout(const FOperatingPanel& Readout)
{
    if (Prompt.IsValid()) Prompt->OperatorPanel=Readout;
}
void FOpeningHUD::Draw(const FString& Hint,double Hold,double Reserve,int Health,double Dt,bool Suppressed,bool Reading,bool Sight)
{
    if (Prompt.IsValid())
    {
        if (Suppressed) Prompt->OperatorPanel.Visible=false;
        Prompt->Reading=Reading && !Suppressed;
        Prompt->Sight=Sight && !Suppressed && !Reading;
        Prompt->Update(Hint,Hold,Reserve,Health,Dt,Suppressed);
    }
}
