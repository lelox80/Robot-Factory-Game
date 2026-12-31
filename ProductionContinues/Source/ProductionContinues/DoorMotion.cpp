#include "SecurityDoor.h"
#include "FactoryGame.h"
#include "Camera/CameraComponent.h"

// Keep the feet on the floor with the capsule on the same side of the leaf
// as the chosen hand. The swept path stops at a frame, other prop or wall.
FVector FSecurityDoor::Stand() const
{
    if (Rolling)
    {
        const double Step=FMath::Sin(4.*UE_DOUBLE_PI*Push);
        return Cart->GetActorLocation()+FVector(8.*Step,96.+3.*FMath::Abs(Step),0);
    }
    const FVector Position=Leaf->GetActorTransform().TransformPositionNoScale({29.,Side*70.,0});
    FVector Target=Position;
    Target.X=FMath::Clamp(Target.X,Origin.X-19.,Origin.X+19.);
    // The operator does not have to walk round the free edge to shut a
    // door that is already on their side of the opening.
    if (Tapped && StartAngle!=0 && (Start.Y-Origin.Y)*StartAngle>0. && Side*StartAngle<0.)
    {
        Target.Y=Origin.Y-Side*159.;
        Target.X=Origin.X+8.;
    }
    return Target;
}

void FSecurityDoor::Follow(FVector Target,double Blend)
{
    const FVector Body=G->Pawn->GetActorLocation();
    Target=FMath::Lerp(Start,Target,Blend);
    Target.Z=Body.Z;
    FHitResult Hit;
    G->Pawn->SetActorLocation(Target,true,&Hit,ETeleportType::None);
}

void FSecurityDoor::BeginAction(bool MoveCart)
{
    Rolling=MoveCart;
    Grabbing=!Rolling;
    Tapped=Sent=false;
    Mouse=G->Hit(EKeys::LeftMouseButton);
    G->Movement->StopMovementImmediately();
    G->Player->SetIgnoreMoveInput(true);
    G->Player->SetIgnoreLookInput(true);
    InitialView=G->Player->GetControlRotation();
    Start=G->Pawn->GetActorLocation();
    Side=Leaf->GetActorTransform().InverseTransformPositionNoScale(Start).Y>=0?1.:-1.;
    StartAngle=Angle;
    Hold=Weight=Focus=Latch=Push=0.;
    if (Rolling) Push=Slide;
    LetGo=-1;
    if (Grabbing)
    {
        Swing=Angle!=0?FMath::Sign(Angle):-Side;
        Goal=Angle;
    }
    Approach=FMath::Clamp(FVector::Dist2D(Start,Stand())/355.,Rolling?.33:.20,Rolling?.76:.59);
    if (Rolling && Start.Y-Origin.Y<128.) Approach+=.24;
    if (Rolling && TallCabinet)
    {
        ShoulderDirection=PushSide();
        if (Barred()) ParkingSide=ShoulderDirection;
        const double X=CabinetBase(Slide).X-ShoulderDirection*94.;
        Approach=.70+FMath::Abs(X-Start.X)/275.;
    }
}

FString FSecurityDoor::PushHint() const
{
    if (LetGo>=0.) return Barred()?TEXT("Barricaded"):TEXT("Door clear");
    if (!TallCabinet) return TEXT("Hold A / D  Roll left / right    E / Click / B  Let go");
    return ShoulderDirection>0. ? TEXT("Hold W  Push right    E / Click / B  Let go") :
                                  TEXT("Hold W  Push left    E / Click / B  Let go");
}

void FSecurityDoor::MoveBarricade(double Dt,double Direction)
{
    // Both fixtures use a rail with 0 at the parking spot and 1 at the door.
    // The operator's stance fixes the cabinet direction for this grip.
    const double Delta=-Direction*(TallCabinet?ParkingSide:1.)*Dt/(TallCabinet?2.18:1.36);
    const double Next=FMath::Clamp(Slide+Delta,0.,1.);
    if (Slide==Next) { Sent=false; return; }
    if (Barred() && Damage>=3) { BreakFree(); return; }
    if (!Sent) Rattle("Metall_Gehen_2",TallCabinet?.69f:.51f,TallCabinet?.5f:Delta<0.?.79f:.65f);
    Sent=true;
    const double Prev=Slide;
    Push=Slide=Next;
    Transform();
    auto Crossed=[&](double Beat){ return Prev<Beat ? Slide>=Beat : Prev>Beat && Slide<=Beat; };
    if (TallCabinet)
    {
        for (double Beat:{.12,.45,.78})
            if (Crossed(Beat))
            {
                Rattle("PlayerBoot",.57f,.83f);
                Rattle("Metall_Gehen_1",.43f,.52f+Beat*.14f);
            }
    }
    else if (Crossed(.27) || Crossed(.69)) Rattle("PlayerBoot",.45f,Slide>.5?.83f:.93f);
    if (Slide==0. || Slide==1.)
    {
        LetGo=Hold;
        Rattle("Latch",TallCabinet?.74f:.61f,TallCabinet?.60f:.72f);
    }
}

FString FSecurityDoor::Operate(double Dt)
{
    using Factory::Smooth;
    if (Rolling && LetGo<0. && (G->Hit(EKeys::B) || G->Hit(EKeys::E) || G->Hit(EKeys::LeftMouseButton)))
    {
        if (Hold>=Approach)
            InitialView=(Cart->GetActorLocation()-G->Eye).Rotation();
        Release();
        return {};
    }
    if (Rolling && TallCabinet) return ShoulderMove(Dt);
    const double Old=Hold;
    Hold+=Dt;
    if (Rolling)
    {
        // Plant the hands first. Give the loaded casters time to turn, then
        // side-step with the cart and ease the handle into its resting stop.
        const double Begin=Approach+.14;
        if (Old<Begin && Hold>=Begin)
        {
            if (FVector::Dist2D(G->Pawn->GetActorLocation(),Stand())>15.)
            {
                Release();
                return TEXT("Step back to reach the bar");
            }
        }
        if (Hold>=Begin && LetGo<0.)
        {
            const int Right=G->Held.Contains(EKeys::D) || G->Held.Contains(EKeys::Right);
            const int Left=G->Held.Contains(EKeys::A) || G->Held.Contains(EKeys::Left);
            MoveBarricade(Dt,Right-Left);
            if (!Rolling) return {};
        }
        const double Settle=LetGo<0.?0.:Hold-LetGo;
        Focus=Smooth(Hold,0.,Approach)*(1.-Smooth(Settle,.08,.40));
        Weight=Smooth(Hold,Approach*.41,Approach)*(1.-Smooth(Settle,.04,.29));
        FVector Position=Stand();
        // Once the fingers have left the bar, step back to the lock so the
        // next E or B works without the player needing to line up again.
        if (Slide==0. && LetGo>=0.)
            Position=FMath::Lerp(Position,Origin+FVector(22.,152.,0.),Smooth(Settle,.25,.81));
        // From an oblique approach, back out of the caster lane before moving sideways.
        const double Clear=Start.Y-Origin.Y<128.?.24:0.;
        if (Clear>0.)
        {
            Position.X=FMath::Lerp(Start.X,Position.X,Smooth(Hold,Clear,Approach));
            Position.Y=FMath::Lerp(Start.Y,Position.Y,Smooth(Hold,0.,Clear));
            Follow(Position,1.);
        }
        else Follow(Position,Smooth(Hold,0.,Approach));
        if (Settle>=(Slide==0.?.81:.40)) Release();
        return Rolling?PushHint():FString();
    }

    const bool Pressing=G->Held.Contains(Mouse?EKeys::LeftMouseButton:EKeys::E);
    if (!Pressing && LetGo<0. && !Tapped)
    {
        Tapped=Hold<.235;
        if (!Tapped)
        {
            LetGo=Hold;
            Goal=Angle;
        }
    }
    const double Down=Approach+.12;
    const double Ease=Smooth(Hold,0.,Approach);
    if (Old<Approach && Hold>=Approach && LetGo<0.) Rattle("Latch",Tapped?.47f:.15f,Tapped?1.f:.89f);
    if (Hold>=Down && LetGo<0.)
    {
        if (Tapped)
        {
            if (!Sent)
            {
                Goal=StartAngle==0?Swing*89.:0.;
                Sent=true;
            }
            // Release the handle as the door swings free on its hinges.
            const bool DrawBack=StartAngle!=0 && (Start.Y-Origin.Y)*StartAngle<=0;
            if (Angle==Goal || (DrawBack ? FMath::Abs(Angle)<16. : FMath::Abs(Angle-StartAngle)>20.))
                LetGo=Hold;
        }
        else
        {
            const int Forward=G->Held.Contains(EKeys::W) || G->Held.Contains(EKeys::Up);
            const int Back=G->Held.Contains(EKeys::S) || G->Held.Contains(EKeys::Down);
            const double Direction=Forward-Back;
            Goal=Swing*FMath::Clamp(FMath::Abs(Angle)+Direction*Dt*48.,0.,89.);
            Push=FMath::FInterpTo(Push,Direction,Dt,10.);
        }
    }
    if (LetGo<0. || !Sent || StartAngle!=0)
        Follow(Stand(),LetGo<0.?Ease:Smooth(LetGo,0.,Approach));
    const double Fade=LetGo<0.?1.:1.-Smooth(Hold-LetGo,0.,.21);
    Weight=Smooth(LetGo<0.?Hold:LetGo,Approach*.22,Approach)*Fade;
    Focus=Ease*Fade;
    Latch=LetGo<0.?Smooth(Hold,Approach-.02,Down-.02):0.;
    if (Fade<=0.) Release();
    return !Tapped && Hold>.23 && LetGo<0.? TEXT("W  Push     S  Pull     Release to stop") : FString();
}

void FSecurityDoor::PoseHands()
{
    if (!G || (!Grabbing && !Rolling)) return;
    if (Rolling && TallCabinet) { PoseShoulder(); return; }
    const FTransform LeafPose=Leaf->GetActorTransform();
    const FTransform Truck=Cart->GetActorTransform();
    const double Handle=Grip+.2*Damage;
    const FVector Key=LeafPose.TransformPositionNoScale(FVector(47,13*Side,1)+
        FRotator(25*Handle,0,0).RotateVector({-11,0,0}));
    const FVector Eye=G->Camera->GetComponentLocation();
    const double Stride=FMath::Sin(Push*UE_DOUBLE_PI*2.);
    const FVector Target=Rolling?Truck.TransformPositionNoScale({0,39,48}):Key;
    // Keep peripheral sight of the opening while operating the latch.
    FVector Offset=Rolling?FVector(0,51,46):LeafPose.TransformVectorNoScale({-15.,Side*49.,39.});
    FVector Lean=Target+Offset-Eye;
    const double Limit=Rolling?42.:43.;
    Lean=Lean.GetClampedToMaxSize(Limit);
    if (Rolling) Lean+=FVector(2.8*Stride,0.,-2.6*FMath::Abs(Stride));
    else Lean+=FVector(0.,0.,-2.*FMath::Abs(Push));
    const FVector Look=Target+FVector(Rolling?0.:-5.,0.,Rolling?11.:8.)-Eye-Lean;
    FRotator LookAt=Look.Rotation();
    if (Tapped && Sent)
    {
        // Don't whip the camera around as the hand comes off the lever.
        LookAt.Pitch=FMath::ClampAngle(LookAt.Pitch,-50.,-5.);
    }
    const FRotator View=FQuat::Slerp(InitialView.Quaternion(),LookAt.Quaternion(),Focus).Rotator();
    G->Player->SetControlRotation(View);
    G->Camera->AddAdditiveOffset(FTransform(FRotator(0,0,Rolling?Stride*.87*Focus:0.).Quaternion(),
        View.UnrotateVector(Lean*Focus)),0.);
    Hands.Animate(*G,LeafPose,Truck,Grabbing?Weight:0.,Rolling?Weight:0.,Side,Handle,Factory::Smooth(Slide));
}
