#pragma once

#include "MillSession.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class SMillCanvas final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMillCanvas) {}
        SLATE_ARGUMENT(TSharedPtr<FMillSession>, Session)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    void Fit();
    bool TestGestures();
    bool SupportsKeyboardFocus() const override { return true; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(420, 320); }
    void Tick(const FGeometry&, double, float) override;
    int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
        FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
    FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
    FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
    FReply OnMouseWheel(const FGeometry&, const FPointerEvent&) override;
    void OnMouseLeave(const FPointerEvent&) override;
    void OnMouseCaptureLost(const FCaptureLostEvent&) override;
    FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override;
    FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;

private:
    enum class EDrag { None, Pan, Draw, Move, Size, Height, Vertex };
    TSharedPtr<FMillSession> Session;
    FVector2f Origin{0, 0}, ViewSize{0, 0}, Pointer{0, 0}, Press{0, 0}, PanStart{0, 0};
    float Zoom = 0.25f; // Slate units per centimetre
    bool bFit = true, bInside = false;
    EDrag Drag = EDrag::None;
    FKey DragButton;
    FMillItem Original;
    FIntPoint Grip{0, 0};
    bool bSkipDock=false;

    FVector2f Screen(int32 X, int32 Y) const;
    FIntPoint Snap(FVector2f P) const;
    FVector2f HeightGrip(const FMillItem& I) const;
    EDrag HitGrip(FVector2f P, FIntPoint& Corner) const;
    int32 Pick(FVector2f P) const;
    TOptional<FMillItem> Preview() const;
};
