#include "SMillCanvas.h"
#include "MillShape.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace MillCanvas
{
    constexpr float MinZoom = 0.003f, MaxZoom = 2.5f;
    const FIntPoint Corners[] = {{-1,-1}, {1,-1}, {1,1}, {-1,1}};

    FVector2f Local(const FGeometry& G, const FPointerEvent& E)
    {
        return FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
    }

    bool Resizable(const FMillItem& I)
    {
        return !I.IsOpening() && I.Kind != TEXT("Start") && I.Kind!=TEXT("DuctRun");
    }

    int32 Order(const FMillItem& I)
    {
        if (I.IsRoom()) return 0;
        if (I.Kind == TEXT("Deck") || I.Kind == TEXT("Shaft")) return 1;
        if (I.IsOpening() || I.Kind == TEXT("Start")) return 3;
        return 2;
    }
}

void SMillCanvas::Construct(const FArguments& Args)
{
    Session = Args._Session;
    check(Session);
    SetClipping(EWidgetClipping::ClipToBounds);
}

void SMillCanvas::Fit()
{
    bFit = true;
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SMillCanvas::Tick(const FGeometry& G, double, float)
{
    const FVector2f Size(G.GetLocalSize());
    if (Size.X < 64 || Size.Y < 64) return;
    if (bFit)
    {
        FBox2f Bounds(ForceInit);
        for (const FMillItem& I : Session->Plan.Items)
        {
            Bounds += FVector2f(I.X, I.Y);
            Bounds += FVector2f(I.Right(), I.Bottom());
        }
        const FVector2f Center = Bounds.bIsValid ? Bounds.GetCenter() : FVector2f(800, 500);
        const FVector2f Span = Bounds.bIsValid ? Bounds.GetSize() : FVector2f(2400, 1600);
        const float FitX = (Size.X - 104) / FMath::Max(Span.X, 800.f);
        const float FitY = (Size.Y - 126) / FMath::Max(Span.Y, 600.f);
        Zoom = FMath::Clamp(FMath::Min(FitX, FitY), MillCanvas::MinZoom, 0.75f);
        Origin = Size * 0.5f - Center * Zoom;
        bFit = false;
    }
    else if (ViewSize != Size)
    {
        Origin += (Size - ViewSize) * 0.5f;
    }
    ViewSize = Size;
}

FVector2f SMillCanvas::Screen(int32 X, int32 Y) const
{
    return Origin + FVector2f(X, Y) * Zoom;
}

FIntPoint SMillCanvas::Snap(FVector2f P) const
{
    const int32 Step = FMath::Max(1, Session->Grid);
    const FVector2f Units = (P - Origin) / (Zoom * Step);
    return FIntPoint(FMath::RoundToInt(Units.X) * Step, FMath::RoundToInt(Units.Y) * Step);
}

FVector2f SMillCanvas::HeightGrip(const FMillItem& I) const
{
    const FVector2f A = Screen(I.X, I.Y), B = Screen(I.Right(), I.Bottom());
    return FVector2f((A.X + B.X) * 0.5f, A.Y > 46 ? A.Y - 30 : A.Y + 30);
}

SMillCanvas::EDrag SMillCanvas::HitGrip(FVector2f P, FIntPoint& Corner) const
{
    const FMillItem* I = Session->Current();
    if (I && !Session->Multi()&&I->Z == Session->Z && MillCanvas::Resizable(*I))
    {
        if (I->IsRoom())
        {
            const FVector2f Diff = P - HeightGrip(*I);
            if (FMath::Abs(Diff.X) <= 42 && FMath::Abs(Diff.Y) <= 12) return EDrag::Height;
            // A door in the selected wall must remain directly draggable.
            if (const FMillItem* Under = Session->Plan.Find(Pick(P)); Under && Under->IsOpening())
                return EDrag::None;
        }
        if(I->Polygon())
        {
            for(int N=0;N<I->Sides();++N)
            {
                auto Q=I->Corner(N);
                if((Screen(Q.X,Q.Y)-P).SizeSquared()<=100){Corner.X=N;return EDrag::Vertex;}
            }
            return EDrag::None;
        }
        for (FIntPoint Dir : MillCanvas::Corners)
        {
            const FVector2f Handle = Screen(Dir.X < 0 ? I->X : I->Right(), Dir.Y < 0 ? I->Y : I->Bottom());
            if ((P - Handle).SizeSquared() <= 81)
            {
                Corner = Dir;
                return EDrag::Size;
            }
        }
        if (I->IsRoom())
        {
            const FVector2f A = Screen(I->X, I->Y), B = Screen(I->Right(), I->Bottom());
            if (P.X >= A.X - 5 && P.Y >= A.Y - 5 && P.X <= B.X + 5 && P.Y <= B.Y + 5)
            {
                Corner.X = FMath::Abs(P.X - A.X) <= 5 ? -1 : FMath::Abs(P.X - B.X) <= 5 ? 1 : 0;
                Corner.Y = FMath::Abs(P.Y - A.Y) <= 5 ? -1 : FMath::Abs(P.Y - B.Y) <= 5 ? 1 : 0;
                if (Corner.X || Corner.Y) return EDrag::Size;
            }
        }
    }
    return EDrag::None;
}

int32 SMillCanvas::Pick(FVector2f P) const
{
    int32 Order = -1, Id = 0;
    for (const FMillItem& I : Session->Plan.Items)
    {
        if (I.Z != Session->Z || MillCanvas::Order(I) < Order) continue;
        const FVector2f A = Screen(I.X, I.Y), B = Screen(I.Right(), I.Bottom());
        const float Margin = I.IsOpening() ? 8.f : 3.f;
        if (P.X >= A.X - Margin && P.Y >= A.Y - Margin && P.X <= B.X + Margin && P.Y <= B.Y + Margin)
        {
            if(I.Polygon()&&!MillShape::Contains(I,(P.X-Origin.X)/Zoom,(P.Y-Origin.Y)/Zoom))continue;
            Order = MillCanvas::Order(I);
            Id = I.Id;
        }
    }
    return Id;
}

TOptional<FMillItem> SMillCanvas::Preview() const
{
    // Let a captured height drag continue above the canvas when the room touches its top edge.
    if ((!bInside && Drag != EDrag::Height) || Drag == EDrag::Pan) return {};
    if(Session->Plotting())return {};
    const FIntPoint At = Snap(Pointer);
    auto Assist=[&](FMillItem Item){return bSkipDock?Item:Session->Dock(Item);};
    if (Drag == EDrag::None)
    {
        if (Session->Tool == TEXT("Select")) return {};
        return Assist(Session->NewItem(At, At));
    }
    const FIntPoint Start = Snap(Press);
    const bool bMoved = (Pointer - Press).SizeSquared() > 9;
    if (Drag == EDrag::Draw)
    {
        FMillItem I = Session->NewItem(Start, bMoved ? At : Start);
        if (bMoved && (I.IsOpening() || I.Kind == TEXT("Start"))) return Session->NewItem(At, At);
        return Assist(I);
    }
    if (!bMoved || Session->Selected != Original.Id || Session->Z != Original.Z) return {};

    FMillItem I = Original;
    if(Drag==EDrag::Vertex)
    {
        TArray<FIntPoint> Points;
        for(int N=0;N<I.Sides();++N)Points.Add(N==Grip.X?At:I.Corner(N));
        FString Why;
        if(!MillShape::Set(I,Points,Why))return {};
        return I;
    }
    if(Session->Multi()){I.X+=At.X-Start.X;I.Y+=At.Y-Start.Y;return I;}
    if (Drag == EDrag::Height)
    {
        I.H = FMath::Max(25, FMath::RoundToInt(I.H / 25.f + (Press.Y - Pointer.Y) / 5.f) * 25);
    }
    else if (Drag == EDrag::Size)
    {
        const int32 Step = FMath::Max(Session->Grid, 1);
        const int32 Right = Grip.X > 0 ? FMath::Max(I.X + Step, At.X) : I.Right();
        const int32 Bottom = Grip.Y > 0 ? FMath::Max(I.Y + Step, At.Y) : I.Bottom();
        if (Grip.X < 0) I.X = FMath::Min(Right - Step, At.X);
        if (Grip.Y < 0) I.Y = FMath::Min(Bottom - Step, At.Y);
        I.W = Right - I.X;
        I.D = Bottom - I.Y;
    }
    else if (I.bMounted)
    {
        if(I.Turn%2) I.X+=At.X-Start.X;
        else I.Y+=At.Y-Start.Y;
    }
    else if (I.IsOpening())
    {
        if (I.W) I.X = At.X - I.W / 2;
        else I.Y = At.Y - I.D / 2;
    }
    else
    {
        I.X += At.X - Start.X;
        I.Y += At.Y - Start.Y;
    }
    if (I.X == Original.X && I.Y == Original.Y && I.W == Original.W &&
        I.D == Original.D && I.H == Original.H) return {};
    return Drag==EDrag::Move?Assist(I):I;
}

FReply SMillCanvas::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
    if (Drag != EDrag::None) return FReply::Handled();
    Pointer = Press = MillCanvas::Local(G, E);
    bInside = true;
    DragButton = E.GetEffectingButton();bSkipDock=E.IsAltDown();
    FReply Reply = FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
    if (DragButton == EKeys::MiddleMouseButton || DragButton == EKeys::RightMouseButton)
    {
        Drag = EDrag::Pan;
        PanStart = Origin;
    }
    else if (DragButton == EKeys::LeftMouseButton)
    {
        if(Session->Plotting()){Session->Point(Snap(Pointer));return Reply;}
        if(E.IsControlDown()&&Session->Tool==TEXT("Select")){Session->Choose(Pick(Pointer),true);return Reply;}
        if (Session->Tool != TEXT("Select")) Drag = EDrag::Draw;
        else
        {
            Drag = HitGrip(Pointer, Grip);
            if (Drag == EDrag::None)
            {
                Session->Choose(Pick(Pointer),false);
                Drag = EDrag::Move;
            }
            if (const FMillItem* I = Session->Current()) Original = *I;
            else Drag = EDrag::None;
        }
    }
    else return FReply::Unhandled();
    Invalidate(EInvalidateWidgetReason::Paint);
    if (Drag != EDrag::None) Reply.CaptureMouse(SharedThis(this));
    return Reply;
}

FReply SMillCanvas::OnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
    const FVector2f P = MillCanvas::Local(G, E);
    bSkipDock=E.IsAltDown();
    const bool bOver = G.IsUnderLocation(E.GetScreenSpacePosition());
    if (Pointer != P || bInside != bOver)
    {
        Pointer = P;
        bInside = bOver;
        if (Drag == EDrag::Pan) Origin = PanStart + Pointer - Press;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    return FReply::Handled();
}

FReply SMillCanvas::OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E)
{
    if (Drag == EDrag::None || E.GetEffectingButton() != DragButton) return FReply::Unhandled();
    OnMouseMove(G, E);
    const TOptional<FMillItem> Item = Preview();
    Drag = EDrag::None;
    if (Item) Session->Commit(*Item);
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled().ReleaseMouseCapture();
}

void SMillCanvas::OnMouseCaptureLost(const FCaptureLostEvent& E)
{
    Drag = EDrag::None;
    Invalidate(EInvalidateWidgetReason::Paint);
    SLeafWidget::OnMouseCaptureLost(E);
}

void SMillCanvas::OnMouseLeave(const FPointerEvent& E)
{
    bInside = false;
    Invalidate(EInvalidateWidgetReason::Paint);
    SLeafWidget::OnMouseLeave(E);
}

FReply SMillCanvas::OnMouseWheel(const FGeometry& G, const FPointerEvent& E)
{
    if (Drag != EDrag::None) return FReply::Handled();
    Pointer = MillCanvas::Local(G, E);
    const float Previous = Zoom;
    Zoom = FMath::Clamp(Zoom * FMath::Pow(1.16f, E.GetWheelDelta()), MillCanvas::MinZoom, MillCanvas::MaxZoom);
    Origin = Pointer - (Pointer - Origin) * (Zoom / Previous);
    Invalidate(EInvalidateWidgetReason::Paint);
    return FReply::Handled();
}

FCursorReply SMillCanvas::OnCursorQuery(const FGeometry& G, const FPointerEvent& E) const
{
    if (Drag == EDrag::Pan || Drag == EDrag::Move) return FCursorReply::Cursor(EMouseCursor::GrabHandClosed);
    if (Session->Tool != TEXT("Select")) return FCursorReply::Cursor(EMouseCursor::Crosshairs);
    const FVector2f P = MillCanvas::Local(G, E);
    FIntPoint Corner = Grip;
    const EDrag Mode = Drag == EDrag::None ? HitGrip(P, Corner) : Drag;
    if (Mode == EDrag::Height) return FCursorReply::Cursor(EMouseCursor::ResizeUpDown);
    if (Mode == EDrag::Size && !Corner.X) return FCursorReply::Cursor(EMouseCursor::ResizeUpDown);
    if (Mode == EDrag::Size && !Corner.Y) return FCursorReply::Cursor(EMouseCursor::ResizeLeftRight);
    if (Mode == EDrag::Size)
        return FCursorReply::Cursor(Corner.X == Corner.Y ? EMouseCursor::ResizeSouthEast : EMouseCursor::ResizeSouthWest);
    return FCursorReply::Cursor(Pick(P) ? EMouseCursor::GrabHand : EMouseCursor::Default);
}

FReply SMillCanvas::OnKeyDown(const FGeometry&, const FKeyEvent& E)
{
    const FKey K = E.GetKey();
    if (K == EKeys::Escape)
    {
        if (Drag == EDrag::None) Session->Use(TEXT("Select"));
        Drag = EDrag::None;
        Invalidate(EInvalidateWidgetReason::Paint);
        return FReply::Handled().ReleaseMouseCapture();
    }
    if (Drag != EDrag::None) return FReply::Handled();
    if(Session->InlineKey(K,E.IsControlDown(),E.IsShiftDown()))return FReply::Handled();
    if (E.IsControlDown())
    {
        if (K == EKeys::Y || (K == EKeys::Z && E.IsShiftDown())) Session->Redo();
        else if (K == EKeys::Z) Session->Undo();
        else if (K == EKeys::D) Session->Duplicate();
        else return FReply::Unhandled();
    }
    else if (K == EKeys::Delete) Session->Remove();
    else if (K == EKeys::R) Session->Rotate();
    else if (K == EKeys::F) Fit();
    else return FReply::Unhandled();
    return FReply::Handled();
}

namespace MillCanvas
{
    using V = FVector2f;
    using C = FLinearColor;
    const C Paper(FColor(17, 27, 34)), Wall(FColor(147, 223, 212)), White(FColor(221, 240, 242));
    const C Amber(FColor(255, 192, 109)), Red(FColor(255, 124, 114)), Muted(FColor(150, 178, 191));

    FString Metres(int32 Value)
    {
        return FString::Printf(TEXT("%.2f m"), Value / 100.);
    }

    struct FInk
    {
        FSlateWindowElementList& Out;
        const FGeometry& G;
        int32 Layer;
        const FSlateBrush* Brush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        TSharedRef<FSlateFontMeasure> Fonts = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        FSlateFontInfo Small = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 9);
        FSlateFontInfo Bold = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 10);

        void Fill(V A, V B, C Color) const
        {
            FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(B - A, FSlateLayoutTransform(A)),
                Brush, ESlateDrawEffect::None, Color);
        }

        void Path(TArray<V> Points, C Color, float Weight = 1.f, bool bDash = false) const
        {
            if (bDash)
                FSlateDrawElement::MakeDashedLines(Out, Layer + 1, G.ToPaintGeometry(), MoveTemp(Points),
                    ESlateDrawEffect::None, Color, Weight, 6);
            else
                FSlateDrawElement::MakeLines(Out, Layer + 1, G.ToPaintGeometry(), MoveTemp(Points),
                    ESlateDrawEffect::None, Color, true, Weight);
        }

        void Frame(V A, V B, C Color, float Weight = 1.f, bool bDash = false) const
        {
            Path({A, V(B.X, A.Y), B, V(A.X, B.Y), A}, Color, Weight, bDash);
        }

        // Room names and equipment tags stay the same size at every zoom.
        void Label(V At, const FString& Text, C Color, float Available, bool bBold = false, bool bPlate = false) const
        {
            const FSlateFontInfo& Font = bBold ? Bold : Small;
            const V Size(Fonts->Measure(Text, Font));
            if (Size.X > Available) return;
            const V P = At - Size * 0.5f;
            if (bPlate)
            {
                const V Pad(5, 2);
                FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(Size + Pad * 2, FSlateLayoutTransform(P - Pad)),
                    Brush, ESlateDrawEffect::None, Paper);
            }
            FSlateDrawElement::MakeText(Out, Layer + 3, G.ToPaintGeometry(Size, FSlateLayoutTransform(P)),
                Text, Font, ESlateDrawEffect::None, Color);
        }

        void Opening(const FMillItem& I, V A, V B, C Color) const
        {
            const V Perp = I.W ? V(0, 1) : V(1, 0);
            const V Cap = Perp * 5;
            Fill(A - Cap, B + Cap, Paper);
            Path({A - Cap, A + Cap}, Color, 2);
            Path({B - Cap, B + Cap}, Color, 2);
            if (I.Kind == TEXT("Window"))
            {
                Path({A - Perp * 2, B - Perp * 2}, Color, 1.5f);
                Path({A + Perp * 2, B + Perp * 2}, Color, 1.5f);
            }
            else
            {
                Path({A, B}, Color, 2, I.Kind == TEXT("Gate"));
                if (I.Kind == TEXT("Door"))
                {
                    const V Leaf = Perp * (B - A).Size();
                    TArray<V> Arc = {A, A + Leaf};
                    for (int32 N = 1; N <= 12; ++N)
                    {
                        const float Angle = N * UE_HALF_PI / 12;
                        Arc.Add(A + Leaf * FMath::Cos(Angle) + (B - A) * FMath::Sin(Angle));
                    }
                    Path(MoveTemp(Arc), Color.CopyWithNewOpacity(0.7f));
                }
            }
        }

        void Symbol(const FMillItem& I, V A, V B, C Color) const
        {
            const V Size = B - A, Mid = (A + B) * 0.5f;
            const bool bStart = I.Kind == TEXT("Start");
            const bool bRun = I.Kind == TEXT("Stair") || I.Kind == TEXT("Belt");
            if (I.Kind == TEXT("Shaft"))
            {
                Path({A, B}, Color);
                Path({V(A.X, B.Y), V(B.X, A.Y)}, Color);
            }
            else if (bStart || bRun || I.Kind == TEXT("Vent"))
            {
                const V Directions[] = {{1,0}, {0,1}, {-1,0}, {0,-1}};
                const V Dir = Directions[I.Turn & 3], Side(-Dir.Y, Dir.X);
                const float Run = (I.Turn & 1) ? Size.Y : Size.X;
                const float Width = (I.Turn & 1) ? Size.X : Size.Y;
                if (bRun)
                {
                    const int32 Count = FMath::Clamp(FMath::FloorToInt(Run / 7), 2, 32);
                    for (int32 N = 1; N < Count; ++N)
                    {
                        const V P = Mid + Dir * (Run * (float(N) / Count - 0.5f));
                        Path({P - Side * Width * 0.5f, P + Side * Width * 0.5f}, Color.CopyWithNewOpacity(0.45f));
                    }
                }
                const float Radius = bStart ? FMath::Max(8.f, Run * 0.35f) : Run * 0.32f;
                const float Wing = bStart ? 5.f : FMath::Min(6.f, Size.GetMin() * 0.25f);
                const V Tip = Mid + Dir * Radius, Neck = Tip - Dir * Wing;
                Path({Mid - Dir * Radius, Tip}, White, 2);
                Path({Neck + Side * Wing, Tip, Neck - Side * Wing}, White, 2);
            }
            else if (Size.GetMin() > 15)
            {
                Label(Mid, I.Kind, White, Size.X - 5);
            }
        }
    };
}

int32 SMillCanvas::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
    FSlateWindowElementList& Out, int32 Base, const FWidgetStyle&, bool) const
{
    using namespace MillCanvas;
    const V Size(G.GetLocalSize());
    FInk Ink{Out, G, Base};
    Ink.Fill(V(0,0), Size, Paper);

    // Keep major lines on whole snap intervals even when minor divisions disappear.
    float Step = FMath::Max(1, Session->Grid) * Zoom;
    while (Step < 9) Step *= 2;
    const C Minor(FColor(28, 42, 51)), Major(FColor(40, 61, 71)), Axis(FColor(59, 91, 98));
    const auto GridColor = [&](int32 N){ return N == 0 ? Axis : N % 5 == 0 ? Major : Minor; };
    Ink.Layer++;
    const int32 X0 = FMath::CeilToInt(-Origin.X / Step), Y0 = FMath::CeilToInt(-Origin.Y / Step);
    for (int32 N = X0; N <= X0 + FMath::CeilToInt(Size.X / Step); ++N)
    {
        const float X = Origin.X + N * Step;
        Ink.Fill(V(X, 0), V(X + 1, Size.Y), GridColor(N));
    }
    for (int32 N = Y0; N <= Y0 + FMath::CeilToInt(Size.Y / Step); ++N)
    {
        const float Y = Origin.Y + N * Step;
        Ink.Fill(V(0, Y), V(Size.X, Y + 1), GridColor(N));
    }

    const int32 Z = Session->Z;
    const int32 Floor = Session->Plan.Floors.IndexOfByKey(Z);
    const auto Adjacent = [&](int32 Level)
    {
        const TArray<int32>& Floors = Session->Plan.Floors;
        return (Floors.IsValidIndex(Floor - 1) && Floors[Floor - 1] == Level) ||
               (Floors.IsValidIndex(Floor + 1) && Floors[Floor + 1] == Level);
    };
    const TOptional<FMillItem> Draft = Preview();
    FString Reason;
    const bool bValid = !Draft || Session->Check(*Draft, Reason);
    const C Feedback = bValid ? Wall : Red;
    const bool bSelect = Session->Tool == TEXT("Select");
    const int32 Hover = bInside && bSelect && Drag == EDrag::None ? Pick(Pointer) : 0;
    const int32 Rise = Session->Rise();

    auto DrawItem = [&](const FMillItem& I, bool bPreview)
    {
        const V A = Screen(I.X, I.Y), B = Screen(I.Right(), I.Bottom());
        if (B.X < -50 || B.Y < -50 || A.X > Size.X + 50 || A.Y > Size.Y + 50) return;
        const V Extent = B - A, Mid = (A + B) * 0.5f;
        if (!bPreview && Draft && I.Id == Draft->Id)
        {
            if (I.IsOpening()) Ink.Path({A,B}, Muted, 2, true);
            else Ink.Frame(A, B, Muted.CopyWithNewOpacity(0.55f), 1, true);
            return;
        }
        const bool bVoid = I.IsRoom() && I.Z < Z && I.Top() > Z;
        if (I.Z != Z && !bVoid)
        {
            if (Session->bGhost && Adjacent(I.Z))
            {
                if (I.IsOpening()) Ink.Path({A,B}, Muted, 2);
                else Ink.Frame(A, B, Muted.CopyWithNewOpacity(0.6f), 1, true);
            }
            return;
        }

        const bool bSelected = bSelect && Session->Marked(I.Id) && (!Draft||Session->Multi()) && !bVoid;
        C Color = I.IsRoom() ? Wall : C(FColor(140,184,218));
        if (I.IsOpening()) Color = Amber;
        if (I.Kind == TEXT("Shaft")) Color = Red;
        if (I.Kind == TEXT("Deck") || I.Kind == TEXT("Stair")) Color = C(FColor(196,172,244));
        if (I.Kind == TEXT("Start")) Color = C(FColor(153,240,153));
        if (I.Kind == TEXT("Belt") || I.Kind == TEXT("Vent")||I.Kind==TEXT("DuctRun")) Color = C(FColor(101,206,227));
        if (I.Id && I.Id == Hover && !I.IsOpening()) Color = White;
        if (bSelected) Color = Amber;
        if (bPreview) Color = Feedback;

        if(I.Polygon())
        {
            TArray<V> Loop;
            for(int N=0;N<=I.Sides();++N)
            {
                auto Q=I.Corner(N);const auto Pt=Screen(Q.X,Q.Y);Loop.Add(Pt);
                if(bSelected||bPreview)Ink.Fill(Pt-V(4,4),Pt+V(4,4),Color);
            }
            Ink.Path(Loop,Color,2.7f,bVoid||bPreview);
            const auto Center=MillShape::Label(I);
            Ink.Label(Screen(Center.X,Center.Y),I.Name,Color,Extent.X-10,true,true);
            return;
        }
        if (I.IsOpening())
        {
            Ink.Opening(I, A, B, Color);
            if (bSelected) Ink.Frame(A - V(5,7), B + V(5,7), Amber);
            return;
        }
        Ink.Fill(A, B, Color.CopyWithNewOpacity(bPreview ? 0.18f : I.IsRoom() ? 0.055f : 0.24f));
        Ink.Frame(A, B, Color, I.IsRoom() ? 3.f : bSelected ? 2.5f : 1.5f, bVoid || bPreview);
        if (!I.IsRoom())
        {
            Ink.Symbol(I, A, B, Color);
            return;
        }
        if (bVoid || I.H > Rise)
        {
            // Clip each diagonal to the room footprint. Restrict work to visible lines.
            const float Start = FMath::Max(A.X + A.Y, 0.f);
            const float End = FMath::Min(B.X + B.Y, Size.X + Size.Y);
            for (float S = Start; S < End; S += 16)
            {
                const float Left = FMath::Max(A.X, S - B.Y), Right = FMath::Min(B.X, S - A.Y);
                Ink.Path({V(Left, S - Left), V(Right, S - Right)}, Color.CopyWithNewOpacity(bVoid ? 0.28f : 0.12f));
            }
        }
        // Keep the central working area clear of room labels in furnished plans.
        const V TitleAt=Extent.Y>=144?V(Mid.X,A.Y+(Extent.X<210?.34f*Extent.Y:31.f)):Mid;
        const bool bDetails = Extent.Y >= 55;
        const FString Name = I.Name.IsEmpty() ? I.Kind : I.Name;
        if (Extent.Y > 24)
            Ink.Label(TitleAt - V(0, bDetails ? 10 : 0), bVoid ? TEXT("OPEN BELOW") : Name, White, Extent.X - 10, true);
        if (bDetails)
        {
            const FString PlanSize = FString::Printf(TEXT("%.2f × %.2f m"), I.W / 100., I.D / 100.);
            const FString Full = PlanSize + TEXT("   H ") + Metres(I.H);
            const V TextSize(Ink.Fonts->Measure(Full, Ink.Small));
            Ink.Label(TitleAt + V(0, 10), TextSize.X <= Extent.X - 10 ? Full : PlanSize, Color, Extent.X - 10);
        }
    };

    // Ghost storeys and open voids are under the active footprint. Paint order matches picking.
    Ink.Layer = Base + 2;
    for (const FMillItem& I : Session->Plan.Items)
        if (I.Z != Z) DrawItem(I, false);
    for (int32 Band = 0; Band <= 3; ++Band)
    {
        Ink.Layer += 4;
        for (const FMillItem& I : Session->Plan.Items)
            if (I.Z == Z && Order(I) == Band) DrawItem(I, false);
    }
    Ink.Layer += 4;
    if (Draft)
    {
        if(Session->Multi()&&Session->Current())for(auto I:Session->Plan.Items)
            if(I.Id!=Draft->Id&&Session->Marked(I.Id))
            {I.X+=Draft->X-Session->Current()->X;I.Y+=Draft->Y-Session->Current()->Y;DrawItem(I,true);}
        DrawItem(*Draft, true);
    }
    if(Session->Plotting())
    {
        const auto Point=Snap(Pointer);
        if(Session->Tool==TEXT("Polygon"))
        {
            TArray<V> Line;
            for(auto Q:Session->Sketch)
            {
                auto Pt=Screen(Q.X,Q.Y);Line.Add(Pt);
                Ink.Fill(Pt-V(4,4),Pt+V(4,4),Line.Num()==1?Amber:Wall);
            }
            if(bInside)Line.Add(Screen(Point.X,Point.Y));
            if(Line.Num()>=2)Ink.Path(Line,Wall,2);
            if(Line.Num()>=3)Ink.Path({Line.Last(),Line[0]},Amber,1,true);
        }
        else
        {
            auto Target=Session->Node(Point);auto Pt=Screen(Target.X,Target.Y);
            if(Session->RouteStart)
            {
                auto Anchor=Screen(Session->RouteStart->X,Session->RouteStart->Y);
                Ink.Frame(Anchor-V(6,6),Anchor+V(6,6),Amber,2);
                TArray<FMillItem> Runs;FString Why;
                if(bInside&&Session->RoutePreview(Point,Runs,Why))for(const auto& Run:Runs)
                {
                    const V L=Screen(Run.X,Run.Y),R=Screen(Run.Right(),Run.Bottom());
                    Ink.Fill(L,R,Wall.CopyWithNewOpacity(.22f));Ink.Frame(L,R,Wall,2,true);
                }
                else if(bInside)Ink.Path({Anchor,Pt},Red,2,true);
            }
            if(bInside)Ink.Fill(Pt-V(4,4),Pt+V(4,4),Amber);
        }
    }

    Ink.Layer += 4;
    const FMillItem* Selected = Session->Current();
    if (bSelect && !Session->Multi() && Selected && Selected->Z == Z && Resizable(*Selected))
    {
        const FMillItem& I = Draft ? *Draft : *Selected;
        if(!I.Polygon())for (FIntPoint Dir : Corners)
        {
            const V P = Screen(Dir.X < 0 ? I.X : I.Right(), Dir.Y < 0 ? I.Y : I.Bottom());
            Ink.Fill(P - V(4,4), P + V(4,4), Amber);
            Ink.Frame(P - V(5,5), P + V(5,5), Paper);
        }
        if (I.IsRoom())
        {
            const V Handle = HeightGrip(I);
            const V A = Screen(I.X, I.Y), B = Screen(I.Right(), I.Bottom());
            const C Guide = Amber.CopyWithNewOpacity(0.7f);
            if (B.X - A.X > 90 && B.Y < Size.Y - 35)
            {
                Ink.Path({V(A.X, B.Y + 9), V(A.X, B.Y + 25)}, Guide);
                Ink.Path({V(B.X, B.Y + 9), V(B.X, B.Y + 25)}, Guide);
                Ink.Path({V(A.X, B.Y + 18), V(B.X, B.Y + 18)}, Guide);
                Ink.Label(V((A.X + B.X) * 0.5f, B.Y + 18), Metres(I.W), Amber, B.X - A.X, false, true);
            }
            if (B.Y - A.Y > 64 && A.X > 54)
            {
                Ink.Path({V(A.X - 43, A.Y), V(A.X - 9, A.Y)}, Guide);
                Ink.Path({V(A.X - 43, B.Y), V(A.X - 9, B.Y)}, Guide);
                Ink.Path({V(A.X - 32, A.Y), V(A.X - 32, B.Y)}, Guide);
                Ink.Label(V(A.X - 32, (A.Y + B.Y) * 0.5f), Metres(I.D), Amber, 62, false, true);
            }
            Ink.Path({V(Handle.X, A.Y), Handle}, Amber, 1.5f);
            Ink.Layer += 4;
            Ink.Fill(Handle - V(42,12), Handle + V(42,12), Paper);
            Ink.Frame(Handle - V(42,12), Handle + V(42,12), Amber, 1.5f);
            const V Tip = Handle - V(33, 0);
            Ink.Path({Tip - V(3,3), Tip - V(0,6), Tip + V(3,-3)}, Amber);
            Ink.Path({Tip - V(3,-3), Tip + V(0,6), Tip + V(3,3)}, Amber);
            Ink.Label(Handle + V(5,0), TEXT("H ") + Metres(I.H), Amber, 70);
        }
    }

    Ink.Layer += 4;
    if (Size.X > 240 && Size.Y > 150)
    {
        // The visual grid coarsens when zoomed out. Keep a true metric scale in view.
        int32 Length = 25;
        while (Zoom * Length < 48) Length *= 2;
        const V From(18, Size.Y - 15), To = From + V(Length * Zoom, 0);
        Ink.Fill(From - V(8, 29), To + V(8, 7), Paper);
        Ink.Path({From - V(0, 5), From, To, To - V(0, 5)}, Muted, 1.5f);
        Ink.Label((From + To) * 0.5f - V(0, 17), Metres(Length), Muted, Length * Zoom + 16);
    }

    Ink.Layer += 4;
    if (Draft)
    {
        const FMillItem& I = *Draft;
        if (Drag == EDrag::None || Drag == EDrag::Draw)
        {
            const FIntPoint At = Snap(Pointer);
            const V P = Screen(At.X, At.Y);
            Ink.Path({P - V(8, 0), P + V(8, 0)}, Feedback, 1.5f);
            Ink.Path({P - V(0, 8), P + V(0, 8)}, Feedback, 1.5f);
        }
        const FString Footprint = I.IsOpening() ? Metres(I.W + I.D) :
            FString::Printf(TEXT("%.2f × %.2f m"), I.W / 100., I.D / 100.);
        const FString Info = I.Kind + TEXT("   ") + Footprint + TEXT("   H ") + Metres(I.H);
        const float Y = FMath::Clamp(Pointer.Y > Size.Y - 68 ? Pointer.Y - 50 : Pointer.Y + 28, 16.f, Size.Y - 40);
        const auto Tooltip = [&](const FString& Text, float LineY, C Tint)
        {
            const V Metric(Ink.Fonts->Measure(Text, Ink.Small));
            const float Edge = Metric.X * 0.5f + 10;
            Ink.Label(V(FMath::Clamp(Pointer.X + Edge, Edge, Size.X - Edge), LineY), Text, Tint, Size.X - 16, false, true);
        };
        Tooltip(Info, Y, Feedback);
        if (!bValid) Tooltip(Reason, Y + 21, Red);
    }
    else if (const FMillItem* I = Session->Plan.Find(Hover); I && !I->IsRoom())
    {
        Ink.Label(V(Size.X * 0.5f, Size.Y - 22), I->Name.IsEmpty() ? I->Kind : I->Name, White, Size.X - 20, true, true);
    }
    return Ink.Layer + 3;
}

// Drive the actual widget handlers with screen-space positions at the active DPI.
bool SMillCanvas::TestGestures()
{
    if(!Session->bTesting)return false;
    const auto G=GetCachedGeometry();
    auto DragAt=[&](FVector2f A,FVector2f B)
    {
        const TSet<FKey> Buttons={EKeys::LeftMouseButton};
        const FVector2D From=G.LocalToAbsolute(A),To=G.LocalToAbsolute(B);
        FPointerEvent Down(0,From,From,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
        FPointerEvent Move(0,To,From,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
        OnMouseButtonDown(G,Down);OnMouseMove(G,Move);OnMouseButtonUp(G,Move);
    };
    Session->Blank();
    DragAt(Screen(600,400),Screen(1800,1200));
    bool Result=Session->Current() && Session->Current()->W==1200 && Session->Current()->D==800;
    if(Result)
    {
        const auto GripPoint=HeightGrip(*Session->Current());
        DragAt(GripPoint,GripPoint-FVector2f(0,40));
        Result=Session->Current()&&Session->Current()->H==600;
    }
    Session->Use(TEXT("Room"));DragAt(Screen(1800,400),Screen(2600,1200));
    Session->Use(TEXT("Door"));DragAt(Screen(1800,800),Screen(1800,800));
    DragAt(Screen(1800,800),Screen(1800,950));
    Result&=Session->Current()&&Session->Current()->IsOpening()&&Session->Current()->Y==870;
    Session->Undo();
    Result&=Session->Current()&&Session->Current()->Y==720;
    Session->Blank();
    Session->Use(TEXT("Polygon"));
    for(const auto& P:TArray<FIntPoint>{{600,400},{1800,400},{1800,800},{1200,800},{1200,1200},{600,1200},{600,400}})
        DragAt(Screen(P.X,P.Y),Screen(P.X,P.Y));
    auto CheckGesture=[&](bool Ok,const TCHAR* What)
    {
        if(!Ok)UE_LOG(LogTemp,Error,TEXT("Mill canvas failed: %s (%d items, %s)"),What,Session->Plan.Items.Num(),*Session->Message);
        Result&=Ok;
    };
    CheckGesture(Session->Current()&&Session->Current()->Polygon()&&Session->Current()->Sides()==6,TEXT("close polygon"));
    DragAt(Screen(1200,800),Screen(1100,750));
    CheckGesture(Session->Current()&&Session->Current()->Outline.Contains(FIntPoint(500,350)),TEXT("drag inner corner"));
    Session->Use(TEXT("Route"));
    DragAt(Screen(800,600),Screen(800,600));
    // A bend inside the left arm avoids the new diagonal edges of the recess.
    DragAt(Screen(950,1000),Screen(950,1000));
    CheckGesture(Session->Plan.Items.Num()==3&&Session->RouteStart.IsSet(),TEXT("route inside polygon"));
    DragAt(Screen(1450,800),Screen(1450,800));
    CheckGesture(Session->RouteStart&&Session->RouteStart->X==950&&Session->Plan.Items.Num()==3,TEXT("do not cut through a diagonal wall"));
    Session->Example();
    UE_LOG(LogTemp,Display,TEXT("Mill canvas gestures %s"),Result?TEXT("PASSED"):TEXT("FAILED"));
    return Result;
}
