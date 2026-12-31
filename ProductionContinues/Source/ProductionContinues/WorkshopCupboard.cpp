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

FString FSecurityDoor::ShoulderMove(double Dt)
{
    using Factory::Smooth;
    const double Old=Hold;
    Hold+=Dt;
    const double Dir=PushSide();
    const double Begin=Approach+.41, End=Begin+2.18;
    const double Align=Approach-.38;
    const FVector Plant=CabinetBase(FirstSlide)+FVector(-Dir*94.,6.,0.);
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
    Weight=Smooth(Hold,Align+.04,Approach+.21)*(1.-Smooth(Hold,End+.16,End+.50));
    Focus=Smooth(Hold,.0,Approach+.12)*(1.-Smooth(Hold,End+.19,End+.97));
    Latch=Smooth(Hold,Approach+.03,Begin+.08)*(1.-Smooth(Hold,End,End+.27));
    if (Old<Begin && Hold>=Begin)
    {
        Destination=1.-FirstSlide;
        Rattle("Metall_Gehen_2",.69f,.5f);
    }
    if (Hold<Begin) return {};
    const double Prev=Push;
    Push=FMath::Clamp((Hold-Begin)/2.18,0.,1.);
    // Three efforts. The cabinet loses speed between each pair of foot plants.
    const double Travel=Push-.037*FMath::Sin(6.*UE_DOUBLE_PI*Push);
    Slide=FMath::Lerp(FirstSlide,Destination,Travel);
    if (Push>=1.) Slide=Destination;
    Transform();
    for (double Beat:{.12,.45,.78})
        if (Prev<Beat && Push>=Beat)
        {
            Rattle("PlayerBoot",.57f,.83f);
            Rattle("Metall_Gehen_1",.43f,.52f+Beat*.14f);
        }
    if (Prev<1. && Push>=1.)
    {
        Braced=Slide>.5;
        Rattle("Latch",.74f,.60f);
    }
    // Back out before returning to the lock, leaving both interactions reachable.
    FVector Point=CabinetBase(Slide)+FVector(-Dir*94.,6.,0.);
    Point.Y=FMath::Lerp(Point.Y,Origin.Y+176.,Smooth(Hold,End+.38,End+.83));
    Point.X=FMath::Lerp(Point.X,Origin.X+34.,Smooth(Hold,End+.82,End+1.24));
    Follow(Point,1.);
    if (Hold>=End+1.27)
    {
        InitialView=FRotator(-14,-101,0);
        Release();
    }
    return {};
}

void FSecurityDoor::PoseShoulder()
{
    const double Dir=PushSide();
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
    const FRotator From=Push>=1.?Return:InitialView;
    const FRotator View=FQuat::Slerp(From.Quaternion(),Aim.Quaternion(),Focus).Rotator();
    G->Player->SetControlRotation(View);
    G->Camera->AddAdditiveOffset(FTransform(FQuat::Identity,View.UnrotateVector(Lean)),0.);
    Hands.Contacts=PoseWorkshopShoulder(*G,Base,Dir,Weight,Drive,Push);
}
