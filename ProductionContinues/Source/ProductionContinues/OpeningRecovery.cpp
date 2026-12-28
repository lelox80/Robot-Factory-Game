#include "OpeningRecovery.h"

#include "FactoryGame.h"
#include "CollisionQueryParams.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateResourceHandle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/SLeafWidget.h"

// One feathered mesh, with the upper lid travelling farther than the lower.
// The widget owns no references or delegates back into the game.
class SOpeningLids final : public SLeafWidget
{
  public:
    SLATE_BEGIN_ARGS(SOpeningLids) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
    }

    void SetOpening(float Value)
    {
        if (Opening != Value)
        {
            Opening = Value;
            Invalidate(EInvalidateWidgetReason::Paint);
        }
    }

  private:
    float Opening = 0.f;

    FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.,1.); }

    int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                  FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (Opening >= 1.f) return Layer;
        if (Opening <= .001f)
        {
            FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(),
                FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")), ESlateDrawEffect::None, FLinearColor::Black);
            return Layer;
        }

        constexpr int32 Columns = 41, Rows = 8;
        const FVector2f Size(Geometry.GetLocalSize());
        const auto& Transform = Geometry.GetAccumulatedRenderTransform();
        const float Shade = .24f*(1.f-Opening)+.69f*(1.f-FMath::SmoothStep(.0f,.135f,Opening));
        const float Strength = 1.f-FMath::SmoothStep(.88f,1.f,Opening);
        TArray<FSlateVertex> Verts;
        TArray<SlateIndex> Indices;
        Verts.Reserve(Columns*Rows);
        Indices.Reserve(6*(Columns-1)*(Rows-1));
        for (int32 I=0; I<Columns; ++I)
        {
            const float U = float(I)/(Columns-1);
            const float X = U*2.f-1.f;
            const float Seam = .57f+.018f*X+.036f*X*X;
            const float Gap = Opening*(1.34f-.54f*X*X*(1.f-.75f*Opening));
            const float Top = Seam-.61f*Gap;
            const float Bottom = Seam+.39f*Gap;
            const float Feather = FMath::Min(.064f,Gap*.32f);
            auto Point = [&](float Y, float Alpha)
            {
                const FVector2f XY(U*Size.X,FMath::Clamp(Y,0.f,1.f)*Size.Y);
                const uint8 A = uint8(FMath::RoundToInt(255.f*Strength*Alpha));
                Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
                    Transform,XY,FVector2f(.5f,.5f),FColor(0,0,0,A)));
            };
            Point(0.f,1.f);
            Point(Top-Feather,1.f);
            Point(Top,.66f+.34f*Shade);
            Point(Top+Feather,Shade);
            Point(Bottom-Feather,Shade);
            Point(Bottom,.56f+.44f*Shade);
            Point(Bottom+Feather,1.f);
            Point(1.f,1.f);
            if (!I) continue;
            for (int32 J=0; J<Rows-1; ++J)
            {
                const int32 A = (I-1)*Rows+J, B = A+Rows;
                Indices.Add(SlateIndex(A));
                Indices.Add(SlateIndex(B));
                Indices.Add(SlateIndex(B+1));
                Indices.Add(SlateIndex(A));
                Indices.Add(SlateIndex(B+1));
                Indices.Add(SlateIndex(A+1));
            }
        }
        FSlateDrawElement::MakeCustomVerts(Elements,Layer,FSlateResourceHandle(),Verts,Indices,nullptr,0,0);
        return Layer;
    }
};

FOpeningRecovery::~FOpeningRecovery()
{
    Finish(true);
}

void FOpeningRecovery::Start(FFactoryGame& Game)
{
    Finish(true);
    if (!IsValid(Game.Camera) || !IsValid(Game.Player) || !IsValid(Game.Pawn) ||
        !IsValid(Game.World) || Game.World->bIsTearingDown) return;

    Camera = Game.Camera;
    Player = Game.Player;
    PreviousLook = Player->GetControlRotation();
    Camera->GetAdditiveOffset(PreviousOffset,PreviousFovOffset);
    const FVector StandingEye = Camera->GetComponentLocation();
    const double Floor = Game.Pawn->GetActorLocation().Z-Game.Pawn->GetSimpleCollisionHalfHeight();
    EyeDrop = FMath::Clamp(StandingEye.Z-Floor-36.,0.,124.);
    Focus = PreviousLook;

    // Aim slightly above the nearest visible kit, clear of its support.
    // A changed layout without a visible kit keeps the incoming direction.
    double Best = MAX_dbl;
    for (FName Key : Game.Field.Kits)
    {
        const auto* Kit = Game.Bindings().FindRef(Key);
        if (!IsValid(Kit) || Kit->IsHidden()) continue;
        const FVector Target = Kit->GetActorLocation()+FVector(0,0,9);
        const FVector Ray = Target-StandingEye;
        if (Ray.SizeSquared()>=Best || Ray.SizeSquared2D()<1.) continue;
        FCollisionQueryParams Query(NAME_None,false,Game.Pawn);
        Query.AddIgnoredActor(Kit);
        if (Game.World->LineTraceTestByChannel(StandingEye,Target,ECC_Visibility,Query)) continue;
        Focus = Ray.Rotation();
        Best = Ray.SizeSquared();
    }

    if (FApp::CanEverRender() && FSlateApplication::IsInitialized() &&
        !FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
    {
        if (auto* Client = Game.World->GetGameViewport(); IsValid(Client))
        {
            Viewport = Client;
            SAssignNew(Blur,SBackgroundBlur)
                .Padding(FMargin(0.f))
                .Visibility(EVisibility::HitTestInvisible)
                [
                    SAssignNew(Lids,SOpeningLids)
                ];
            Client->AddViewportWidgetContent(Blur.ToSharedRef(),80);
        }
    }
    Elapsed = 0.;
    Player->SetControlRotation(Focus);
    Apply();
}

void FOpeningRecovery::Apply()
{
    using Factory::Smooth;
    // Preserve the sharp impact. Slow the attempts to focus and the final rise.
    const double T = Elapsed<=2. ? FMath::Min(Elapsed,1.) : 1.+(Elapsed-2.)*4.6/6.4;
    // Two failed attempts to focus, then a short blink as the head lifts.
    const double First = Smooth(T,1.04,1.49)*(1.-Smooth(T,1.57,1.78));
    const double Second = Smooth(T,2.01,2.65)*(1.-Smooth(T,2.92,3.10));
    const double Blink = Smooth(T,4.12,4.25)*(1.-Smooth(T,4.30,4.65));
    const double Awake = .80*Smooth(T,3.23,3.94)+.20*Smooth(T,4.33,4.97);
    const double Aperture = .15*First+.45*Second+Awake*(1.-Blink);
    if (Blur && Lids)
    {
        const double Defocus = 8.5-3.1*Smooth(T,2.14,2.91)-3.4*Smooth(T,3.32,4.08);
        const double Sharp = Smooth(T,4.36,5.31);
        Blur->SetBlurStrength(Aperture>.001 ? float((Defocus+2.6*Blink)*(1.-Sharp)) : 0.f);
        Lids->SetOpening(float(Aperture));
    }

    // Raise the viewpoint in world Z so turning toward the kit cannot push the
    // camera through the rollers. Pitch and roll live only in the view offset.
    const double Brace = Smooth(T,1.14,1.70)*(1.-Smooth(T,1.70,2.03));
    const double Rise = .09*Brace+.23*Smooth(T,2.02,2.92)
                      + .48*Smooth(T,3.12,4.21)+.29*Smooth(T,4.32,5.51);
    const double Down = 1.-Rise;
    const double Settle = Smooth(T,4.35,4.85)*(1.-Smooth(T,4.85,5.57));
    const double Roll = -47.*Down+4.5*Brace+2.1*Settle;
    const double Pitch = 6.*Down-5.*Second-4.1*Blink-1.6*Settle;
    const FRotator Tilt(Pitch,10.*Down-2.8*Second,Roll);
    const FVector Offset = Focus.UnrotateVector(FVector(0,0,-EyeDrop*Down)) + FVector(0,-8.*Down,0);
    Camera->ClearAdditiveOffset();
    Camera->AddAdditiveOffset(FTransform(Tilt.Quaternion(),Offset),0.f);
}

void FOpeningRecovery::Tick(FFactoryGame& Game, double Dt)
{
    if (!Active()) return;
    if (!Camera.IsValid() || !Player.IsValid() || Camera.Get()!=Game.Camera ||
        Player.Get()!=Game.Player || !IsValid(Game.World) || Game.World->bIsTearingDown)
    {
        Finish(true);
        return;
    }
    Elapsed += FMath::Max(0.,Dt);
    if (Elapsed+1.e-6 >= 8.40)
        Finish(false);
    else
        Apply();
}

void FOpeningRecovery::Reset(FFactoryGame&)
{
    Finish(true);
}

void FOpeningRecovery::Finish(bool bInterrupted)
{
    if (!Active()) return;
    Elapsed = -1.;
    if (Blur && FSlateApplication::IsInitialized())
    {
        Blur->SetVisibility(EVisibility::Collapsed);
        if (Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Blur.ToSharedRef());
    }
    Lids.Reset();
    Blur.Reset();
    Viewport.Reset();
    if (Camera.IsValid() && IsValid(Camera->GetWorld()) && !Camera->GetWorld()->bIsTearingDown)
    {
        Camera->ClearAdditiveOffset();
        if (!PreviousOffset.Equals(FTransform::Identity) || PreviousFovOffset!=0.f)
            Camera->AddAdditiveOffset(PreviousOffset,PreviousFovOffset);
    }
    if (bInterrupted && Player.IsValid() && IsValid(Player->GetWorld()) && !Player->GetWorld()->bIsTearingDown)
        Player->SetControlRotation(PreviousLook);
    Camera.Reset();
    Player.Reset();
}
