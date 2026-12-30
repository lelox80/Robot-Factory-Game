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
    FirstSlide=Slide;
    StartAngle=Angle;
    Hold=Weight=Focus=Latch=Push=0.;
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
        const double X=CabinetBase(Slide).X-PushSide()*94.;
        Approach=.70+FMath::Abs(X-Start.X)/275.;
    }
}

FString FSecurityDoor::Operate(double Dt)
{
    using Factory::Smooth;
    if (Rolling && TallCabinet) return ShoulderMove(Dt);
    const double Old=Hold;
    Hold+=Dt;
    if (Rolling)
    {
        // Plant the hands first. Give the loaded casters time to turn, then
        // side-step with the cart and ease the handle into its resting stop.
        const double Begin=Approach+.14;
        const double End=Begin+1.36;
        Focus=Smooth(Hold,0.,Approach)*(1.-Smooth(Hold,End+.08,End+.40));
        Weight=Smooth(Hold,Approach*.41,Approach)*(1.-Smooth(Hold,End+.04,End+.29));
        if (Old<Begin && Hold>=Begin)
        {
            if (FVector::Dist2D(G->Pawn->GetActorLocation(),Stand())>15.)
            {
                Release();
                return TEXT("Step back to reach the bar");
            }
            Destination=FirstSlide>.5?0.:1.;
            Rattle("Metall_Gehen_2",.51f,FirstSlide>.5?.79f:.65f);
        }
        const double Prev=Push;
        Push=FMath::Clamp((Hold-Begin)/1.36,0.,1.);
        if (Push>0.)
        {
            // Transform applies the eased displacement. Reverse uses the same rail.
            Slide=FMath::Lerp(FirstSlide,Destination,Push);
            Transform();
            if ((Prev<.27 && Push>=.27) || (Prev<.69 && Push>=.69))
                Rattle("PlayerBoot",.45f,Push>.5?.83f:.93f);
            if (Prev<1. && Push>=1.)
            {
                Braced=Slide>.5;
                Cart->SetActorEnableCollision(true);
                Rattle("Latch",.61f,.72f);
            }
        }
        FVector Position=Stand();
        // Once the fingers have left the bar, step back to the lock so the
        // next E or B works without the player needing to line up again.
        if (FirstSlide>.5)
            Position=FMath::Lerp(Position,Origin+FVector(22.,152.,0.),Smooth(Hold,End+.25,End+.81));
        // From an oblique approach, back out of the caster lane before moving sideways.
        const double Clear=Start.Y-Origin.Y<128.?.24:0.;
        if (Clear>0.)
        {
            Position.X=FMath::Lerp(Start.X,Position.X,Smooth(Hold,Clear,Approach));
            Position.Y=FMath::Lerp(Start.Y,Position.Y,Smooth(Hold,0.,Clear));
            Follow(Position,1.);
        }
        else Follow(Position,Smooth(Hold,0.,Approach));
        if (Hold>=End+(FirstSlide>.5?.81:.40)) Release();
        return {};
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
