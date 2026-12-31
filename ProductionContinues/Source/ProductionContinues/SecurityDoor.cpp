#include "SecurityDoor.h"
#include "FactoryGame.h"
#include "WorkshopCupboard.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
constexpr double Span=128., OpenAngle=89.;
const FVector Pivot(-Span*.5,0,0);
const FLinearColor Ink(.031f,.033f,.027f), Edge(.134f,.159f,.15f), Paint(.24f,.32f,.28f),
                   Steel(.41f,.42f,.38f), Ochre(.81f,.36f,.044f), Rust(.235f,.077f,.033f);

// The cutout follows the screen, independent of the selected lens and aspect ratio.
class SLockAperture final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLockAperture) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const double Half=Geo.GetLocalSize().X*.5, H=Geo.GetLocalSize().Y/240.;
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        for (int I=0;I<240;++I)
        {
            const double Y=I-109.;
            const double Circle=FMath::Sqrt(FMath::Max(0.,84.*84.-Y*Y));
            const double Slot=(Y>0 && Y<116)?14.+.19*Y:0.;
            const double R=FMath::Min(Half,H*FMath::Max(Circle,Slot));
            auto Strip=[&](double X,double W,FLinearColor Color){
                if (W<=0.) return;
                const auto Place=Geo.ToPaintGeometry(FVector2f(W,H+1.),FSlateLayoutTransform(FVector2f(X,I*H)));
                FSlateDrawElement::MakeBox(Out,Layer,Place,White,ESlateDrawEffect::None,Color);
            };
            Strip(0,Half-R,FLinearColor::Black);
            Strip(Half+R,Half-R,FLinearColor::Black);
            if (R>4*H)
            {
                Strip(Half-R,4*H,FLinearColor(.028f,.018f,.01f,.75f));
                Strip(Half+R-4*H,4*H,FLinearColor(0,0,0,.68f));
            }
        }
        return Layer;
    }
};
}

bool FSecurityDoor::Setup(FFactoryGame& Game)
{
    G=&Game;
    auto Solid=[&](FVector Pos,FVector Size,FLinearColor Color){
        auto* A=Lab::Box(Game,Origin+Pos,Size,{},nullptr,true);
        Lab::Tint(A,Color);
        A->GetStaticMeshComponent()->SetCastShadow(true);
        A->GetStaticMeshComponent()->CanCharacterStepUpOn=ECB_No;
        return A;
    };
    // Existing 200 x 288 workshop portal. Keep the navmesh continuous through its centre.
    Frame.Init(Game,Origin,{});
    Solid({0,0,260},{200,17,56},Edge);
    for (double S:{-1.,1.})
    {
        Solid({83*S,0,116},{34,17,232},Edge);
        Frame.Box({68*S,0,116},{5,24,232},Steel);
        Frame.Box({80*S,0,116},{11,20,232},Ink);
        Frame.Box({0,S*10,236},{136,5,8},Steel);
        for (int I=-5;I<=5;++I)
            Frame.Box({10.*I,11*S,250},{8.5,2,12},I%2?Ink:Ochre,{26,0,0});
        for (double Z:{22.,112.,209.})
        {
            Frame.Rod({-65,S*4,Z-9},{-65,S*4,Z+9},3,Ink);
            Frame.Box({-71,S*10,Z},{12,4,11},Edge);
        }
    }
    Leaf=Solid({0,0,116},{128,6,230},Paint);
    Leaf->Tags.Add("SecurityDoor");
    Skin.Init(Game,Origin,{});
    Lever.Init(Game,Origin,{});
    for (double S:{-1.,1.})
    {
        // Pressed panels, kick plate, lower ventilation grille and replaceable lock set.
        Skin.Box({64,S*3.,17},{124,1.3,30},Edge);
        Skin.Box({64,S*3.,152},{91,1.4,116},Edge);
        Skin.Box({64,S*3.7,152},{84,1.,109},Paint);
        for (double X:{8.,120.})
        {
            Skin.Box({X,S*3.,116},{6,2,226},Edge);
            for (double Z:{9.,30.,66.,150.,224.})
                Skin.Disc({X,S*4,Z},1.2,1.1,Steel,{0,90,0});
        }
        Skin.Box({60,S*3.,56},{76,1,39},Ink);
        for (int J=0;J<6;++J) Skin.Box({60,S*4,42.+J*5.7},{73,3,4},Edge,{0,0,22});
        Skin.Box({111,S*4.,108},{15,3,42},Ink);
        Skin.Box({111,S*5.,108},{13,2,39},Steel);
        Skin.Disc({111,S*6.,117},5,2,Edge,{0,90,0});
        Skin.Disc({111,S*6.,100},5.7,2,Ochre,{0,90,0});
        Skin.Disc({111,S*7.,101},2.4,.8,Ink,{0,90,0});
        Skin.Box({111,S*7.1,98},{2.5,.9,5},Ink);
        Lever.Rod({0,S*5,0},{0,S*13,0},2,Steel);
        Lever.Box({-10,S*13,0},{22,4,4},Ochre);
        Lever.Box({-21,S*11,0},{4,7,4},Ochre);
    }
    // Long split in the lock stile, progressively peeled away with each impact.
    for (int I=0;I<4;++I)
    {
        Tear[I].Init(Game,Origin,{});
        for (double S:{-1.,1.})
        {
            const double Z=I==0?137.:I==1?85.:I==2?181.:51.;
            const double Dir=I%2?1.:-1.;
            for (int J=0;J<5;++J)
            {
                const double X=124.-J*9., H=Z-Dir*(J*5.+(J%2)*3.);
                Tear[I].Box({X,5*S,H},{14,2,8},Rust,{Dir*27,0,0});
                Tear[I].Box({X,6*S,H},{13,1.7,4},Ink,{Dir*27,0,0});
                Tear[I].Box({X,7*S,H+5},{12,2,3},Steel,{Dir*27,0,Dir*S*36});
            }
        }
    }

    Cabinet=Lab::Mesh(Game,TEXT("/Game/Kits/Field/ToolCabinet"),Origin,{});
    Cart=Solid({0,55,47},{81,57,90},Ink);
    Cart->GetStaticMeshComponent()->SetVisibility(false);
    Cart->Tags.Add("SecurityCart");
    Rails.Init(Game,Origin,{});
    Rails.Box({0,0,11},{84,58,4},Edge);
    for (double S:{-1.,1.})
    {
        Rails.Box({S*41,0,49},{4,58,74},Rust);
        for (double X:{-33.,33.})
        {
            Rails.Disc({X,S*23,6},6,7,Ink,{0,90,0});
            Rails.Disc({X,S*27,6},2.7,1,Steel,{0,90,0});
        }
        Rails.Rod({38,S*19,75},{55,S*19,86},2,Ochre);
        Rails.Box({0,S*29,86},{86,3,6},Ochre);
    }
    Rails.Rod({55,-19,86},{55,19,86},2,Ochre);
    // A worker faces the wide side to move the cabinet across the doorway.
    for (double S:{-1.,1.})
    {
        Rails.Rod({S*36,28,83},{S*36,39,94},2.1,Steel);
        Rails.Rod({S*35,39,94},{S*15,39,94},2.12,Ink);
        for (double X:{15.,35.}) Rails.Rod({S*(X-.65),39,94},{S*(X+.65),39,94},2.35,Steel);
    }
    Rails.Rod({-37,39,94},{37,39,94},1.95,Ochre);
    Cupboard.Init(Game,Origin,{});
    BuildWorkshopCupboard(Cupboard);
    Scope=Game.World->SpawnActor<ACameraActor>();
    Scope->Tags.Add("WorkshopSystemFixture");
    Scope->GetCameraComponent()->bConstrainAspectRatio=false;
    Scope->GetCameraComponent()->FieldOfView=78;
    Reset();
    return true;
}

void FSecurityDoor::Rattle(FName Name,float Level,float Pitch) const
{
    if (auto* Audio=G->Sounds.FindRef(Name))
        UGameplayStatics::PlaySoundAtLocation(G->World,Audio,Origin+FVector(0,0,110),Level,Pitch);
}

void FSecurityDoor::Release()
{
    if (!Busy()) return;
    if (Mask && IsValid(G->World) && G->World->GetGameViewport())
        G->World->GetGameViewport()->RemoveViewportWidgetContent(Mask.ToSharedRef());
    Mask.Reset();
    if (IsValid(G->Player))
    {
        if (Grabbing || Rolling) G->Player->SetControlRotation(InitialView);
        if (Looking && IsValid(G->Pawn) && G->Player->GetViewTarget()==Scope) G->Player->SetViewTarget(G->Pawn);
        G->Player->SetIgnoreLookInput(false);
        G->Player->SetIgnoreMoveInput(false);
    }
    if (Grabbing && IsValid(G->Pawn))
    {
        LastHeld=G->Time;
        LastStand=G->Pawn->GetActorLocation();
    }
    Grabbing=Looking=Rolling=false;
    Hands.Contacts=0;
    Weight=Focus=Latch=0;
    LetGo=-1;
}

void FSecurityDoor::Shutdown()
{
    Release();
    G=nullptr;
}

void FSecurityDoor::Reset()
{
    if (!G) return;
    Release();
    SelectBarricade(false);
    Angle=Goal=Grip=Slide=Destination=Kick=Hold=0;
    Braced=Ruined=false;
    LastHeld=-100.;
    Damage=0;
    Leaf->SetActorEnableCollision(true);
    Cart->SetActorEnableCollision(true);
    for (auto& Scar:Tear) Scar.Show(false);
    Transform();
}

void FSecurityDoor::Jump(bool Barricaded,bool Tall)
{
    if (!G) return;
    Reset();
    if (Tall) SelectBarricade(true);
    if (Barricaded)
    {
        Slide=Destination=1.;
        Braced=true;
        Transform();
    }
    if (Tall)
    {
        Transform();
        G->Place(Origin+FVector(44,184,100),-103);
        G->Player->SetControlRotation({-14,-103,0});
    }
    else
    {
        G->Place(Origin+FVector(0,152,100),-90);
        G->Player->SetControlRotation(Barricaded?FRotator(-13,-90,0):FRotator(-18,-64,0));
    }
    G->bOpen=false;
}

void FSecurityDoor::Transform()
{
    const double Shake=ImpactSide*Kick*FMath::Sin(19.*Kick);
    const FRotator R(0,Angle+Shake*(1.9+Damage*.65),Ruined?5.:0.);
    const FVector P=Origin+Pivot;
    Leaf->SetActorLocationAndRotation(P+R.RotateVector({64,0,116}),R);
    Skin.Move(P,R);
    Lever.Move(P+R.RotateVector({111,0,117}), (R.Quaternion()*FRotator(25.*Grip+5.*Damage,0,0).Quaternion()).Rotator());
    for (int I=0;I<FMath::Min(4,Damage);++I) Tear[I].Move(P,R);
    if (TallCabinet)
    {
        const FVector Base=CabinetBase(Slide)+FVector(0,Shake*2.,0);
        const FRotator Tilt(0,0,Shake*.95);
        Cart->SetActorLocationAndRotation(Base+Tilt.RotateVector({0,0,93}),Tilt);
        Cupboard.Move(Base,Tilt);
        return;
    }
    const double T=Factory::Smooth(Slide);
    const FVector Base=Origin+FVector((1.-T)*165,56+Shake*3*T,0);
    const FRotator Heading(0,5.*FMath::Sin(UE_DOUBLE_PI*T),0);
    Cart->SetActorLocationAndRotation(Base+FVector(0,0,46),Heading);
    Rails.Move(Base,Heading);
    Cabinet->SetActorLocationAndRotation(Base+FVector(0,0,13),Heading);
}

bool FSecurityDoor::Intersects(FVector2D From,FVector2D To,double Radius) const
{
    if (!G) return false;
    auto Crosses=[&](AStaticMeshActor* Part,FVector Extent)
    {
        if (!Part->GetActorEnableCollision()) return false;
        const FTransform T=Part->GetActorTransform();
        const double Z=T.GetLocation().Z;
        const FVector A=T.InverseTransformPositionNoScale(FVector(From,Z));
        const FVector B=T.InverseTransformPositionNoScale(FVector(To,Z));
        const FBox Bounds=FBox(-Extent,Extent).ExpandBy(Radius);
        return Bounds.IsInsideOrOn(A) || FMath::LineBoxIntersection(Bounds,A,B,B-A);
    };
    return Crosses(Leaf,{64,3,115}) || Crosses(Cart,TallCabinet?FVector(49,27,93):FVector(40.5,28.5,45));
}

void FSecurityDoor::OpenForPatrol(FVector2D From)
{
    if (!G || Ruined || Braced || Slide>0 || Busy() || FMath::Abs(Goal)>=OpenAngle) return;
    Swing=Angle!=0 ? FMath::Sign(Angle) : From.Y<Origin.Y?1.:-1.;
    Goal=Swing*OpenAngle;
    Rattle("Latch",.22f);
}

void FSecurityDoor::BreakFree()
{
    Release();
    Ruined=true;
    Braced=false;
    Destination=0;
    Goal=OpenAngle*ImpactSide;
    Leaf->SetActorEnableCollision(false);
    if (Slide>0) Cart->SetActorEnableCollision(false);
    Rattle("Latch",.9f,.57f);
}

bool FSecurityDoor::Strike(FVector2D From)
{
    if (!Blocks()) return false;
    ImpactSide=From.Y<Origin.Y?1.:-1.;
    Kick=1;
    ++Damage;
    Rattle(Factory::Indexed(TEXT("Hammer_"),FMath::Min(4,Damage)),.92f,1.08f-Damage*.075f);
    if (Damage<=4) Tear[Damage-1].Show(true);
    if (Damage>=(Braced?5:3)) BreakFree();
    Transform();
    return Ruined;
}

void FSecurityDoor::Animate(double Dt)
{
    const double GripTarget=Grabbing ? Latch : (Goal!=Angle && !Ruined ? 1.:0.);
    if (Kick==0 && Angle==Goal && Grip==GripTarget && Slide==Destination) return;
    Grip=FMath::FInterpConstantTo(Grip,GripTarget,Dt,11.);
    Kick=FMath::Max(0.,Kick-2.6*Dt);
    const FVector Body=G->Pawn->GetActorLocation()-Origin-Pivot;
    const double Radius=G->Pawn->GetCapsuleComponent()->GetScaledCapsuleRadius()+5.;
    if (Slide!=Destination && !Rolling)
    {
        const double NextSlide=FMath::FInterpConstantTo(Slide,Destination,Dt,Ruined?2.9:.95);
        // Walking into the rolling cabinet pauses its travel until the player steps clear.
        auto Distance=[&](double T)
        {
            if (TallCabinet)
            {
                const FVector P=Body+Origin+Pivot-CabinetBase(T);
                return FVector2D(P.X-FMath::Clamp(P.X,-49.,49.),P.Y-FMath::Clamp(P.Y,-27.,27.)).Size();
            }
            const double X=Body.X+Pivot.X-165.*(1.-Factory::Smooth(T));
            const double Y=Body.Y-56.;
            return FVector2D(X-FMath::Clamp(X,-43.,43.),Y-FMath::Clamp(Y,-30.,30.)).Size();
        };
        if (Ruined || Distance(NextSlide)>=Radius || Distance(NextSlide)>=Distance(Slide))
            Slide=NextSlide;
        if (Slide==Destination)
        {
            Braced=Slide>0;
            Cart->SetActorEnableCollision(true);
            Rattle("Latch",.52f,.68f);
        }
    }
    auto Clearance=[&](double A)
    {
        const FVector Local=FRotator(0,A,0).UnrotateVector(Body);
        return FVector2D(Local.X-FMath::Clamp(Local.X,0.,Span),Local.Y).Size();
    };
    // Sweep the leaf in short arcs. A player can stop it with their shoulder and back away.
    double Budget=Ruined && Slide>.63 ? 0. : Dt*(Ruined?310.:Grabbing?192.:168.);
    while (Angle!=Goal && Budget>0)
    {
        const double Step=FMath::Min(2.,Budget);
        const double Next=Angle+FMath::Clamp(Goal-Angle,-Step,Step);
        if (!Ruined && Clearance(Next)<Radius && Clearance(Next)<Clearance(Angle))
        {
            Goal=Angle;
            break;
        }
        Angle=FMath::Abs(Next-Goal)<.001?Goal:Next;
        Budget-=Step;
        if (Angle==0) Rattle("Latch",Grabbing?.13f:.45f,.79f);
    }
    Transform();
}

bool FSecurityDoor::InReach() const
{
    const FVector Body=G->Pawn->GetActorLocation()-Origin;
    if (Body.Size2D()>198 || FMath::Abs(Body.X)>96 || Body.Z>175) return false;
    // A fully open leaf can be just outside the original view after a push.
    // Permit a quick re-grip in place, never after walking away or crossing.
    if (Angle!=0 && G->Time-LastHeld<1.6 && FVector::DistSquared(LastStand,G->Pawn->GetActorLocation())<22.*22.)
        return true;
    const FVector Face=Origin+FVector(0,0,124);
    // When the leaf swings out of sight its frame remains a valid close target.
    for (FVector Target:{Face,Leaf->GetActorLocation()})
    {
        const FVector Line=Target-G->Eye;
        if (Line.Size()>208 || (Line.GetSafeNormal()|G->Forward)<.67) continue;
        FHitResult Hit;
        if (!G->World->LineTraceSingleByChannel(Hit,G->Eye,Target,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(SecurityDoor),false,G->Pawn)) ||
            Hit.GetActor()==Leaf || Hit.GetActor()==Cart) return true;
    }
    return false;
}

void FSecurityDoor::Engage(bool Peek)
{
    if (!Peek)
    {
        BeginAction(false);
        return;
    }
    G->Movement->StopMovementImmediately();
    G->Player->SetIgnoreMoveInput(true);
    G->Player->SetIgnoreLookInput(true);
    Side=G->Pawn->GetActorLocation().Y>Origin.Y?1.:-1.;
    Looking=true;
    Azimuth=Elevation=0;
    Scope->GetCameraComponent()->PostProcessSettings=G->Camera->PostProcessSettings;
    Scope->SetActorLocationAndRotation(Origin+FVector(47,-Side*9,101),FRotator(4,-Side*90.,0));
    G->Player->SetViewTarget(Scope);
    if (G->World->GetGameViewport() && FApp::CanEverRender())
    {
        Mask=SNew(SLockAperture);
        G->World->GetGameViewport()->AddViewportWidgetContent(Mask.ToSharedRef());
    }
}

FString FSecurityDoor::Tick(double Dt,bool Allow)
{
    if (!G) return {};
    Animate(Dt);
    if (!Allow || Ruined || G->bOpen)
    {
        Release();
        return {};
    }
    if (Looking)
    {
        if (!G->Held.Contains(EKeys::RightMouseButton)) Release();
        else
        {
            float X,Y;
            G->Player->GetInputMouseDelta(X,Y);
            Azimuth=FMath::Clamp(Azimuth+X*.21,-24.,24.);
            Elevation=FMath::Clamp(Elevation+Y*.21,-12.,14.);
            Scope->SetActorRotation(FRotator(4+Elevation,-Side*90.+Azimuth,Kick*3*FMath::Sin(19.*Kick)));
        }
        return {};
    }
    if (Grabbing || Rolling) return Operate(Dt);
    const bool OnCase=AimingAtCabinet();
    if (!OnCase && !InReach()) return {};
    const FVector Local=G->Pawn->GetActorLocation()-Origin;
    const bool Inside=Local.Y>0;
    const bool Closed=Angle==0 && Goal==0;
    if (Slide!=Destination) return TallCabinet?TEXT("Moving cabinet"):TEXT("Moving cart");
    if (OnCase && !Closed) return TEXT("Close the door first");
    if (Closed && Inside)
    {
        const bool UseCase=OnCase && (G->Hit(EKeys::E) || G->Hit(EKeys::LeftMouseButton));
        if (G->Hit(EKeys::B) || UseCase)
        {
            if (!G->Movement->IsMovingOnGround() || Local.Z<80.) return TEXT("Stand to push");
            if (Braced && Damage>=3) { BreakFree(); return {}; }
            if (TallCabinet && Braced)
            {
                const bool Left=G->Held.Contains(EKeys::A) || G->Held.Contains(EKeys::Left);
                const bool Right=G->Held.Contains(EKeys::D) || G->Held.Contains(EKeys::Right);
                ParkingSide=Left && !Right ? -1. : 1.;
            }
            BeginAction(true);
            return {};
        }
        if (OnCase)
        {
            if (TallCabinet && Braced) return TEXT("A + B  Push left    D + B  Push right    E  Push");
            return Braced ? TEXT("E / Click / B  Move aside") : TEXT("E / Click / B  Barricade");
        }
    }
    if (Closed && G->Held.Contains(EKeys::RightMouseButton))
    {
        Engage(true);
        return {};
    }
    if (Braced && TallCabinet && Inside) return TEXT("A + B  Push left    D + B  Push right    RMB  Peek");
    if (Braced) return Inside?TEXT("B  Clear   RMB  Peek"):TEXT("Blocked   RMB  Peek");
    if (G->Hit(EKeys::E) || G->Hit(EKeys::LeftMouseButton))
    {
        if (!G->Movement->IsMovingOnGround() || Local.Z<48.) return TEXT("Stand or crouch to reach the handle");
        Engage(false);
        return TEXT("Hold and use W / S");
    }
    if (!Closed) return TEXT("E or LMB  Close    Hold + W / S  Ease");
    return Inside?TEXT("E or LMB  Open    Hold + W / S  Ease    RMB  Peek    B  Barricade"):
                  TEXT("E or LMB  Open    Hold + W / S  Ease    RMB  Peek");
}
