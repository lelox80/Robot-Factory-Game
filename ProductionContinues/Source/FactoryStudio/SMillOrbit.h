#pragma once
#include "MillSession.h"
#include "MillControls.h"
#include "Widgets/SLeafWidget.h"

// Orthographic construction view. The camera lives entirely in the editor.
// No preview actors are spawned, and the same plan is used by both views.
class SMillOrbit final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMillOrbit) {}
        SLATE_ARGUMENT(TSharedPtr<FMillSession>,Session)
        SLATE_ARGUMENT(TSharedPtr<FMillControls>,Controls)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void Fit();
    void Cancel();
    void Isolate(bool Value);
    bool TestGestures();
    bool SupportsKeyboardFocus() const override {return true;}
    FVector2D ComputeDesiredSize(float) const override {return {360,300};}
    void Tick(const FGeometry&,double,float) override;
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override;
    void OnMouseLeave(const FPointerEvent&) override;
    void OnMouseCaptureLost(const FCaptureLostEvent&) override;
    FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override;
    FReply OnKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
    TSharedPtr<FMillSession> Session;
    TSharedPtr<FMillControls> Controls;
    enum class EMode { Idle,Orbit,Pan,Draw,Move,Height,Resize };
    EMode Mode=EMode::Idle;
    bool bFit=true,bSolo=false,bInside=false,bFree=false,bSkipDock=false;
    float Yaw=.53f,Pitch=.56f,Zoom=.2f;
    FVector Pivot=FVector::ZeroVector;
    FVector2f Size{0,0},Pan{0,0},Press{0,0},Pointer{0,0},InitialPan{0,0};
    float InitialYaw=0,InitialPitch=0;
    FKey Button;
    FMillItem Source;
    FVector2f Project(FVector Point) const;
    FVector Plane(FVector2f Point,double Elevation) const;
    int32 WorkZ() const {return Session->Z+(Session->Tool==TEXT("Route")?Session->RouteLift:0);}
    FIntPoint Snap(FVector2f Point) const;
    FVector2f Grip(const FMillItem& I) const;
    int32 Pick(FVector2f Point) const;
    FMillItem Opening(FVector2f At) const;
    TOptional<FMillItem> MountAt(FVector2f At, FMillItem Item) const;
    TOptional<FMillItem> Draft() const;
    void Frame();
};
