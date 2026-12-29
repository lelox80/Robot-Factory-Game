#include "RobotRecognition.h"
#include "FactoryGame.h"
#include "TerminalFont.h"
#include "Camera/CameraActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Rendering/DrawElements.h"
#include "SceneView.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
struct FReading
{
    const TCHAR* Name;
    FVector2D Center;
    double Radius;
    double Score;
    AActor* Object;
    FVector Point;
};
}

// Use the same 360-line lattice as the robot lens and the terminal's 5x7 ROM.
// The marks are open at the centre so an object can still be aimed at.
class SRobotLabels final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SRobotLabels) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        Font.Reset(TerminalFont::Create());
    }
    TArray<FReading,TInlineAllocator<3>> Marks;
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const double Scale=Geo.GetLocalSize().Y/360.;
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const FLinearColor Ink(.009f,.006f,.002f,.78f), Amber(1.f,.72f,.31f,.91f);
        auto Rect=[&](double X,double Y,double W,double H,FLinearColor Color,const FSlateBrush* Brush,int Depth)
        {
            const auto Place=Geo.ToPaintGeometry(FVector2f(W*Scale,H*Scale),
                FSlateLayoutTransform(FVector2f(X*Scale,Y*Scale)));
            FSlateDrawElement::MakeBox(Out,Layer+Depth,Place,Brush,ESlateDrawEffect::None,Color);
        };
        FSlateBrush Glyph;
        Glyph.ImageType=ESlateBrushImageType::FullColor;
        Glyph.SetResourceObject(Font.Get());
        TArray<const TCHAR*,TInlineAllocator<3>> Named;
        for (const FReading& M:Marks)
        {
            // Adjacent objects of the same kind share one caption.
            const bool Repeat=Named.ContainsByPredicate([&](const TCHAR* Name){ return FCString::Strcmp(Name,M.Name)==0; });
            const double R=M.Radius,X=M.Center.X,Y=M.Center.Y;
            for (double I:{-1.,1.})
                for (double J:{-1.,1.})
                {
                    const double U=X+I*R,V=Y+J*R;
                    for (int Pass=0;Pass<2;++Pass)
                    {
                        const double T=Pass?1.:2.;
                        auto C=Pass?Amber:Ink;
                        if (Repeat) C.A*=.54f;
                        Rect(U-(I>0?4.:0.)-.5*T,V-.5*T,4+T,T,C,White,Pass);
                        Rect(U-.5*T,V-(J>0?4.:0.)-.5*T,T,4+T,C,White,Pass);
                    }
                }
            if (Repeat) continue;
            Named.Add(M.Name);
            const double W=FCString::Strlen(M.Name)*6.-1.;
            double U=X-W*.5;
            const double V=Y-R-12;
            Rect(U-3,V-2,W+6,11,Ink,White,0);
            for (const TCHAR* Ch=M.Name;*Ch;++Ch,U+=6.)
            {
                const int Index=*Ch-32;
                const FVector2f UV((Index%16)/16.f,(Index/16)/8.f);
                Glyph.SetUVRegion(FBox2f(UV,UV+FVector2f(5.f/TerminalFont::Width,7.f/TerminalFont::Height)));
                Rect(U,V,5,7,Amber,&Glyph,1);
            }
        }
        return Layer+1;
    }
private:
    TStrongObjectPtr<UTexture2D> Font;
};

void FRobotRecognition::Start(FFactoryGame& Game,ACameraActor* Sensor)
{
    Stop();
    Camera=Sensor;
    Player=Game.Player;
    Targets.Add({Game.Pawn,TEXT("OPERATOR"),.55});
    // Discover once per link, then resolve only weak references to live parts.
    // Bind to the moving lever, doors and heads rather than to their parent pivots.
    static const TMap<FName,const TCHAR*> Tags={
        {"Sensor.Relay",TEXT("RELAY")},{"Sensor.R04",TEXT("R04")},
        {"Sensor.CCTV",TEXT("CCTV")},{"Sensor.Video",TEXT("VIDEO")},
        {"Sensor.Scope",TEXT("SCOPE")},{"Sensor.Power",TEXT("POWER")},
        {"Sensor.Remote",TEXT("CONTROL")},{"LockerDoor",TEXT("LOCKER")},
        {"HealthKit",TEXT("FIRST AID")}};
    static const TMap<FName,const TCHAR*> Meshes={
        {"SM_LockerDoor",TEXT("LOCKER")},{"SM_TerminalCase",TEXT("TERMINAL")},
        {"FirstAid",TEXT("FIRST AID")},{"LooseStone",TEXT("STONE")},{"Tin",TEXT("TIN")},
        {"EnamelCup",TEXT("CUP")},{"Flask",TEXT("FLASK")},{"ToolCabinet",TEXT("TOOLS")},
        {"Pallet60",TEXT("PALLET")},{"Pallet105",TEXT("PALLET")},{"Pallet155",TEXT("PALLET")}};
    const auto* Head=Game.Bindings().FindRef("A_Head");
    for (TActorIterator<AStaticMeshActor> It(Game.World);It;++It)
    {
        const UStaticMesh* Mesh=It->GetStaticMeshComponent()->GetStaticMesh();
        if (!Mesh) continue;
        const TCHAR* Name=nullptr;
        for (const auto& Tag:It->Tags)
            if ((Name=Tags.FindRef(Tag))) break;
        if (*It==Head) Name=TEXT("TYPE A");
        const FName Kind=Mesh->GetFName();
        if (!Name) Name=Meshes.FindRef(Kind);
        if (!Name || (It->ActorHasTag("WorkshopSystemFixture") && Kind=="SM_TerminalCase")) continue;
        const bool Surface=Kind=="ToolCabinet" || Kind=="Pallet60" || Kind=="Pallet105" || Kind=="Pallet155";
        // The power cabinet's shields rotate at -10.2 cm and extend another 0.725 cm.
        // The other instrument faces sit just ahead of the glass, clear of the hull.
        const double Depth=It->ActorHasTag("Sensor.Power")?11.5:It->ActorHasTag("LabGlass")?1.:0.;
        Targets.Add({*It,Name,It->ActorHasTag("Sensor.Relay")?.65:.0,Surface,Depth});
    }
    if (Game.World->GetGameViewport() && FApp::CanEverRender())
    {
        Overlay=SNew(SRobotLabels);
        Viewport=Game.World->GetGameViewport();
        Viewport->AddViewportWidgetContent(Overlay.ToSharedRef());
    }
}

void FRobotRecognition::Stop()
{
    if (Overlay && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Overlay.Reset();
    Viewport.Reset();
    Targets.Reset();
    Camera.Reset();
    Player.Reset();
    Visible.Reset();
}

bool FRobotRecognition::HasLabel(const TCHAR* Name) const
{
    return Name && Visible.ContainsByPredicate([Name](const TCHAR* Label){ return FCString::Strcmp(Label,Name)==0; });
}

void FRobotRecognition::Update(double)
{
    Visible.Reset();
    if (Overlay)
    {
        Overlay->Marks.Reset();
        Overlay->Invalidate(EInvalidateWidgetReason::Paint);
    }
    if (!Camera.IsValid() || !Player.IsValid()) return;
    // The camera manager can still have the prior view on the first frame of a link.
    FMinimalViewInfo View;
    Camera->GetCameraComponent()->GetCameraView(0,View);
    int32 W=0,H=0;
    Player->GetViewportSize(W,H);
    if (W<=0 || H<=0) { W=1280; H=720; }
    FSceneViewProjectionData Projection;
    Projection.SetViewRectangle(FIntRect(0,0,W,H));
    const auto* Local=Player->GetLocalPlayer();
    FMinimalViewInfo::CalculateProjectionMatrixGivenViewRectangle(View,
        (Local?Local:GetDefault<ULocalPlayer>())->AspectRatioAxisConstraint,Projection.GetViewRect(),Projection);
    const double Width=360.*W/H;
    const double Focal=180.*Projection.ProjectionMatrix.M[1][1];
    TArray<FReading,TInlineAllocator<32>> Candidates;
    for (const FTarget& T:Targets)
    {
        AActor* A=T.Actor.Get();
        if (!A || A->IsHidden() || Player->HiddenActors.Contains(A)) continue;
        const auto* Root=A->GetRootComponent();
        if (!Root || !Root->IsVisible()) continue;
        FVector Point=Root->Bounds.Origin;
        if (T.PanelDepth>0.)
        {
            Point=A->GetActorLocation()-A->GetActorForwardVector()*T.PanelDepth;
            if (FVector::DotProduct(View.Location-Point,A->GetActorForwardVector())>=0.) continue;
        }
        // The Workshop uses separate solid boxes for the pallet and tool chest.
        // Aim at the visible face of their oriented mesh rather than inside the box.
        if (T.Surface)
        {
            const auto* Part=Cast<UStaticMeshComponent>(Root);
            if (!Part || !Part->GetStaticMesh()) continue;
            const FTransform& Frame=Part->GetComponentTransform();
            const FVector Extent=Part->GetStaticMesh()->GetBoundingBox().GetExtent();
            if (Extent.GetMin()<=0.) continue;
            const FVector Direction=Frame.InverseTransformVector(View.Location-Point);
            const double Ratio=(Direction/Extent).GetAbsMax();
            if (Ratio<=1.) continue;
            Point+=Frame.TransformVector(Direction/Ratio)+(View.Location-Point).GetSafeNormal()*2.;
        }
        const FVector LocalPoint=View.Rotation.UnrotateVector(Point-View.Location);
        if (LocalPoint.X<32. || LocalPoint.SizeSquared()>2200.*2200.) continue;
        const double Pixel=Focal/LocalPoint.X;
        const double Size=Root->Bounds.SphereRadius*Pixel;
        if (Size<2.2) continue;
        const double X=FMath::RoundToDouble(Width*.5+LocalPoint.Y*Pixel);
        const double Y=FMath::RoundToDouble(180.-LocalPoint.Z*Pixel);
        const double Radius=FMath::Clamp(FMath::RoundToDouble(.54*Size),10.,25.);
        if (X<45 || X>Width-45 || Y<Radius+30 || Y>307-Radius) continue;
        const double Score=T.Priority+FMath::Min(Size,45.)*.01-
            FVector2D(X-Width*.5,Y-180.).Size()*.003;
        Candidates.Add({T.Name,{X,Y},Radius,Score,A,Point});
    }
    Candidates.Sort([](const FReading& A,const FReading& B){ return A.Score>B.Score; });
    TArray<FBox2D,TInlineAllocator<3>> Used;
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(RobotRecognition),false,Camera.Get());
    int Budget=16;
    for (const FReading& M:Candidates)
    {
        const double Half=FMath::Max(M.Radius+4.,3.*FCString::Strlen(M.Name)+6.);
        const FBox2D Box(M.Center-FVector2D(Half,M.Radius+17),M.Center+FVector2D(Half,M.Radius+4));
        if (Used.ContainsByPredicate([&](const FBox2D& B){ return B.Intersect(Box); })) continue;
        if (--Budget<0) break;
        FHitResult Hit;
        if (Camera->GetWorld()->LineTraceSingleByChannel(Hit,View.Location,M.Point,ECC_Visibility,Trace)
            && Hit.GetActor()!=M.Object && (!Hit.GetActor() || !Hit.GetActor()->IsAttachedTo(M.Object))) continue;
        Used.Add(Box);
        if (Overlay) Overlay->Marks.Add(M);
        Visible.Add(M.Name);
        if (Visible.Num()==3) break;
    }
}
