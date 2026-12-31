#include "WorkshopSwim.h"
#include "FactoryGame.h"
#include "FloodHall.h"
#include "WorkerMovement.h"

void FWorkshopSwim::Setup(FFactoryGame& Game,FWorkerMovement& Movement)
{
    G=&Game;
    Worker=&Movement;
    Stand=G->Pawn->GetSimpleCollisionHalfHeight();
}

void FWorkshopSwim::Enter()
{
    // Keep the feet in place when someone crawls off the lip. Use the same
    // standing capsule, eye and pitch for the entire dive and both exits.
    const FRotator View=G->Player->GetControlRotation();
    // Measure the actual fall before Place clears the jump velocity and
    // before applying the swimming speed cap to the first stroke.
    const FVector Approach=G->Movement->Velocity;
    Impact=.2+.2*FMath::Min(1.,Approach.Size2D()/500.)+.6*Factory::Smooth(-Approach.Z,90.,400.);
    Velocity=Approach.GetClampedToMaxSize(350.);
    FVector P=G->Pawn->GetActorLocation();
    P.Z+=Stand-G->Pawn->GetSimpleCollisionHalfHeight();
    G->Place(P,View.Yaw);
    G->Player->SetControlRotation(View);
    G->Movement->DisableMovement();
    G->Player->SetIgnoreMoveInput(true);
    Swimming=true;
    G->NoiseRadius=0.;
}

void FWorkshopSwim::Leave()
{
    if (!Swimming) return;
    if (Pulling) Worker->Rig.Traverse.Stop(*G,true);
    G->Movement->SetMovementMode(MOVE_Walking);
    G->Player->SetIgnoreMoveInput(false);
    Velocity=FVector::ZeroVector;
    Swimming=Submerged=Sprint=Pulling=WaitRelease=false;
    Rate=Impact=0.;
}

void FWorkshopSwim::Reset()
{
    Leave();
    Reserve=1.;
}

bool FWorkshopSwim::Tick(double Dt,bool Allow)
{
    if (!G) return false;
    if (Drowned()) return true;
    const FVector P=G->Pawn->GetActorLocation();
    const bool InPool=P.X<FFloodHall::StartX && P.X>FFloodHall::EndX &&
        FMath::Abs(P.Y-FFloodHall::CenterY)<FFloodHall::HalfWidth;
    if (Pulling)
    {
        // Worker.Update owns grip timing, energy, pose and movement. Keep
        // the swimmer's move lock until both feet have crossed the lip.
        if (Worker->Rig.Traverse.Active())
        {
            // A held rise key must not immediately undo a deliberate drop.
            WaitRelease=G->Held.Contains(EKeys::SpaceBar);
            Reserve=FMath::Min(1.,Reserve+Dt/3.);
            return true;
        }
        Pulling=false;
        G->NoiseRadius=0.;
    }
    if (Swimming && !InPool) Leave();
    if (!Swimming)
    {
        // A round capsule can remain perched on either lip, even with its feet
        // below the deck. Hand over to swept swimming before the walking solver
        // catches it there. Use overhang, not approach speed or view direction.
        const double Feet=P.Z-G->Pawn->GetSimpleCollisionHalfHeight();
        const double Overhang=FMath::Min(FFloodHall::StartX-P.X,P.X-FFloodHall::EndX);
        const bool OffDeck=Feet<-3. || (Feet<=3. && Overhang>.6*G->Pawn->GetSimpleCollisionRadius());
        if (!Allow || !InPool || !OffDeck)
        {
            if (Reserve<1.) Reserve=FMath::Min(1.,Reserve+Dt/3.);
            return false;
        }
        Enter();
    }
    if (!Allow || Dt<=0.) return true;
    Stroke(Dt);

    // A small dead band keeps ripples and head movement from switching
    // breathing and the underwater lens back and forth at the waterline.
    const double Eye=G->Camera->GetComponentLocation().Z;
    Submerged=Eye<FFloodHall::WaterZ+(Submerged?2.:-2.);
    Reserve=FMath::Clamp(Reserve+Dt*(Submerged?-1./(Sprint?10.:18.):1./3.),0.,1.);
    if (Drowned())
    {
        Sprint=false;
        Rate=0.;
    }
    return true;
}

void FWorkshopSwim::Stroke(double Dt)
{
    auto Down=[this](const FKey& Key){ return G->Held.Contains(Key); };
    const bool Rise=Down(EKeys::SpaceBar) || G->Hit(EKeys::SpaceBar);
    if (!Rise || G->Hit(EKeys::SpaceBar)) WaitRelease=false;
    const bool Dive=Down(EKeys::C) || Down(EKeys::LeftControl) || Down(EKeys::RightControl);
    const FRotator View=G->Player->GetControlRotation();
    const FVector Ahead=View.Vector();
    const FVector Flat=FRotator(0,View.Yaw,0).Vector();
    // Explicit depth commands override pitch. A level gaze holds the dive.
    const FVector Aim=Rise || Dive || FMath::Abs(Ahead.Z)<(Submerged?.12:.26) ? Flat : Ahead;
    FVector Wish=Aim*(Down(EKeys::W)-Down(EKeys::S))+
        (FVector::UpVector^Flat)*(Down(EKeys::D)-Down(EKeys::A));
    Wish.Z+=Rise-Dive;
    const FVector P=G->Pawn->GetActorLocation();
    const double Eye=G->Camera->GetComponentLocation().Z;
    const double Gap=FFloodHall::WaterZ+22.-Eye;
    const bool NearStart=FFloodHall::StartX-P.X<95.;
    const bool NearEnd=P.X-FFloodHall::EndX<95.;
    if (Rise && !WaitRelease && !Dive && Gap>=-2. && Gap<=12. &&
        ((NearStart && Wish.X>=-.1) || (NearEnd && Wish.X<=.1)) && Worker->GripFromWater())
    {
        Pulling=true;
        Velocity=FVector::ZeroVector;
        Sprint=false;
        Rate=0.;
        return;
    }

    Sprint=!Wish.IsNearlyZero() && (Down(EKeys::LeftShift) || Down(EKeys::RightShift));
    FVector Target=Wish.GetSafeNormal()*(Sprint?350.:225.);
    // Buoyant near the surface, neutrally balanced at depth. The last few
    // centimetres of an ascent slow down before the eyes clear the water.
    if (Gap<0. && Target.Z>=0.) Target.Z=FMath::Max(-245.,Gap*8.);
    else if (Gap>=0. && Gap<75. && Target.Z==0.) Target.Z=FMath::Min(115.,Gap*5.);
    Velocity=FMath::Lerp(Velocity,Target,1.-FMath::Exp(-Dt*10.));
    if (Velocity.SizeSquared()<.25) Velocity=FVector::ZeroVector;
    FVector Delta=Velocity*Dt;
    if (Gap>=0. && Delta.Z>Gap)
    {
        Delta.Z=Gap;
        Velocity.Z=0.;
    }
    UMovementComponent& Move=*G->Movement;
    FHitResult Hit;
    Move.SafeMoveUpdatedComponent(Delta,G->Pawn->GetActorQuat(),true,Hit);
    if (Hit.IsValidBlockingHit())
    {
        const FVector Normal=Hit.Normal;
        Velocity=FVector::VectorPlaneProject(Velocity,Normal);
        Move.SlideAlongSurface(Delta,1.f-Hit.Time,Normal,Hit,false);
    }
    Rate=FVector::Dist(P,G->Pawn->GetActorLocation())/Dt;
    Sprint=Sprint && Rate>5.;
}
