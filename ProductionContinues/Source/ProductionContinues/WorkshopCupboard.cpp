#include "WorkshopCupboard.h"
#include "SecurityDoor.h"
#include "FactoryGame.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

void FSecurityDoor::SelectBarricade(bool Tall)
{
    TallCabinet=Tall;
    ParkingSide=1.;
    Cupboard.Show(Tall);
    Cabinet->SetActorHiddenInGame(Tall);
    Rails.Show(!Tall);
    // One physical blocker for both fixtures, never two overlapping colliders.
    Cart->SetActorScale3D(Tall?FVector(.98,.54,1.86):FVector(.81,.57,.90));
}

FVector FSecurityDoor::CabinetBase(double Fraction) const
{
    // Leave the latch, keyway and a strip of the painted leaf visible on the right.
    return Origin+FVector(FMath::Lerp(159.*ParkingSide,-24.,Factory::Smooth(Fraction)),62.,0.);
}

bool FSecurityDoor::AimingAtCabinet() const
{
    if (G->Eye.Y<=Origin.Y) return false;
    FHitResult Hit;
    return G->World->LineTraceSingleByChannel(Hit,G->Eye,G->Eye+G->Forward*242.,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(ShoulderCabinet),false,G->Pawn)) && Hit.GetActor()==Cart;
}

double FSecurityDoor::PushSide() const
{
    // At either parking stop the only available push is back toward the door.
    // Everywhere else brace on the side the operator approached.
    if (Slide==0.) return -ParkingSide;
    return G->Pawn->GetActorLocation().X<CabinetBase(Slide).X ? 1. : -1.;
}

FString FSecurityDoor::ShoulderMove(double Dt)
{
    using Factory::Smooth;
    const double Old=Hold;
    Hold+=Dt;
    const double Dir=ShoulderDirection;
    const double Begin=Approach+.41;
    const double Align=Approach-.38;
    const FVector Plant=CabinetBase(Slide)+FVector(-Dir*94.,6.,0.);
    // Cross in front, then step into the gap on the pushing side. On reversal
    // change shoulders by walking around the case, never through it.
    if (Hold<=Begin)
    {
        FVector Point=Plant;
        Point.X=FMath::Lerp(Start.X,Plant.X,Smooth(Hold,.32,Align));
        Point.Y=FMath::Lerp(Start.Y,Origin.Y+157.,Smooth(Hold,0.,.32));
        Point.Y=FMath::Lerp(Point.Y,Plant.Y,Smooth(Hold,Align,Approach));
        Follow(Point,1.);
    }
    if (Old<Approach && Hold>=Approach)
    {
        if (FVector::Dist2D(G->Pawn->GetActorLocation(),Plant)>9.)
        {
            Release();
            return TEXT("Make room beside the cabinet");
        }
        Rattle("PlayerCloth",.62f,.81f);
    }
    if (Hold>=Begin && LetGo<0.)
    {
        const bool Forward=G->Held.Contains(EKeys::W) || G->Held.Contains(EKeys::Up);
        MoveBarricade(Dt,Forward?Dir:0.);
        if (!Rolling) return {};
    }
    const double Settle=LetGo<0.?0.:Hold-LetGo;
    Weight=Smooth(Hold,Align+.04,Approach+.21)*(1.-Smooth(Settle,.16,.50));
    Focus=Smooth(Hold,.0,Approach+.12)*(1.-Smooth(Settle,.19,.97));
    Latch=Smooth(Hold,Approach+.03,Begin+.08)*(1.-Smooth(Settle,0.,.27));
    if (Hold<Begin) return PushHint();
    // Back out before returning to the lock, leaving both interactions reachable.
    FVector Point=CabinetBase(Slide)+FVector(-Dir*94.,6.,0.);
    Point.Y=FMath::Lerp(Point.Y,Origin.Y+176.,Smooth(Settle,.38,.83));
    Point.X=FMath::Lerp(Point.X,Origin.X+34.,Smooth(Settle,.82,1.24));
    Follow(Point,1.);
    if (Settle>=1.27)
    {
        InitialView=FRotator(-14,-101,0);
        Release();
    }
    return Rolling?PushHint():FString();
}

void FSecurityDoor::PoseShoulder()
{
    const double Dir=ShoulderDirection;
    const FVector Base=CabinetBase(Slide);
    const double Step=FMath::Sin(6.*UE_DOUBLE_PI*Push);
    const double Drive=Latch*(.94+.06*FMath::Cos(6.*UE_DOUBLE_PI*Push));
    const FVector Eye=G->Camera->GetComponentLocation();
    const FVector Brace=Base+FVector(-Dir*(89.-8.*Drive),6.+2.*Step,157.-9.*Drive-2.*Step*Step);
    const FVector Lean=(Brace-Eye).GetClampedToMaxSize(36.)*Weight;
    // Keep the side seam in view as the working shoulder takes the load.
    const FVector Track=Base+FVector(-Dir*39.,0.,119.);
    const FVector Look=FMath::Lerp(Track,Base+FVector(-Dir*49.,-22.,122.),Weight);
    FRotator Aim=(Look-Eye-Lean).Rotation();
    Aim.Roll=Dir*Drive*(7.+1.55*Step);
    const FRotator Return=FRotator(-14,-101,0);
    const FRotator From=LetGo>=0.?Return:InitialView;
    const FRotator View=FQuat::Slerp(From.Quaternion(),Aim.Quaternion(),Focus).Rotator();
    G->Player->SetControlRotation(View);
    G->Camera->AddAdditiveOffset(FTransform(FQuat::Identity,View.UnrotateVector(Lean)),0.);
    Hands.Contacts=PoseWorkshopShoulder(*G,Base,Dir,Weight,Drive,Push);
}
