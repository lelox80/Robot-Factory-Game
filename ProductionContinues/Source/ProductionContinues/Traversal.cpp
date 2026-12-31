#include "Traversal.h"
#include "FactoryGame.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
using namespace Factory;

namespace
{
const FVector Up = FVector::UpVector;
constexpr double MaxClimb = 210., LowLimit = 126.;
}

const TCHAR *FTraversal::Name() const
{
    if (Kind == ETraverse::Vault) return TEXT("Vault");
    if (Kind == ETraverse::StepUp) return TEXT("Step up");
    if (Slip>0) return TEXT("Slipping");
    if (Dropping) return TEXT("Let go");
    return Phase < .18 ? TEXT("Jump") : Hanging() ? TEXT("Hanging") : TEXT("Pull up");
}

double FTraversal::Weight() const
{
    return Smooth(Phase,0,.15)*(1-Smooth(Phase,.81,1))*(1-Smooth(Slip,.45,1.));
}

bool FTraversal::Clear(FFactoryGame &Game, FVector From, FVector To) const
{
    FCollisionQueryParams Query(NAME_None,false,Game.Pawn);
    // On dry land the body folds around the measured support. The swim
    // pull-up clears the bank with the entire standing capsule.
    if (!WaterStart && Support.IsValid()) Query.AddIgnoredComponent(Support.Get());
    auto Shape = FCollisionShape::MakeCapsule(Game.Pawn->GetSimpleCollisionRadius(),Half);
    return !Game.World->SweepTestByChannel(From,To,FQuat::Identity,ECC_Pawn,Shape,Query);
}

bool FTraversal::Start(FFactoryGame &Game, double JumpHeight, bool Running, bool FromWater)
{
    auto *Pawn = Game.Pawn;
    FCollisionQueryParams Params(NAME_None,false,Pawn);
    auto Trace = [&](FHitResult &Hit,FVector From,FVector To){
        return Game.World->LineTraceSingleByChannel(Hit,From,To,ECC_Pawn,Params);
    };
    StartPos = Pawn->GetActorLocation();
    Half = Pawn->GetSimpleCollisionHalfHeight();
    View = Game.Player->GetControlRotation().GetNormalized();
    FVector Aim = FRotator(0,View.Yaw,0).Vector();
    FHitResult Floor, Front, Top;
    if (!FromWater && !Trace(Floor,StartPos,StartPos-Up*(Half+12))) return false;
    const FVector Foot = FromWater ? StartPos-Up*Half : Floor.ImpactPoint;
    const FVector Probe = Foot+Up*(JumpHeight+.1);
    if (!Trace(Front,Probe,Probe+Aim*(Running ? 164 : 103))) return false;
    if (FromWater)
    {
        if (!Front.GetActor() || !Front.GetActor()->ActorHasTag("WaterExit")) return false;
    }
    else if (Front.GetActor() && Front.GetActor()->ActorHasTag("NoTraversal")) return false;
    Forward = -Front.ImpactNormal.GetSafeNormal2D();
    if (FMath::Abs(Front.ImpactNormal.Z)>.14 || (Forward|Aim)<.80) return false;
    // Project the capsule onto the face so an angled approach does not drift along it.
    FVector Face = Foot+Forward*((Front.ImpactPoint-Foot)|Forward);
    if (LedgeInset) Face+=Forward*LedgeInset(Front);
    auto Down = [&](FHitResult &Hit,FVector At){
        return Trace(Hit,At+Up*(MaxClimb+8),At-Up*12);
    };
    if (!Down(Top,Face+Forward*4) || Top.ImpactNormal.Z<.94 ||
        Top.GetComponent()!=Front.GetComponent()) return false;
    Height = Top.ImpactPoint.Z-Foot.Z;
    if (Height<=JumpHeight || Height>MaxClimb+.01) return false;
    Edge = Face+Up*Height;
    const FVector Right = Up^Forward;
    auto Supported = [&](double Depth,double Side){
        FHitResult Surface;
        return Down(Surface,Face+Forward*Depth+Right*Side) && Surface.ImpactNormal.Z>.94 &&
            FMath::Abs(Surface.ImpactPoint.Z-Edge.Z)<2.;
    };
    // Two secure handholds, and either a standing footprint or a clear landing beyond the rail.
    if (!Supported(4,-22) || !Supported(4,22)) return false;
    ETraverse Choice;
    if (Supported(43,0))
    {
        if (!Supported(75,0) || !Supported(44,30) || !Supported(44,-30)) return false;
        EndPos = Edge+Forward*45+Up*(Half+2);
        Choice = FromWater || Height>LowLimit ? ETraverse::PullUp : ETraverse::StepUp;
        Duration = Choice==ETraverse::PullUp ? 1.32+.003*(Height-LowLimit) : .81;
    }
    else
    {
        if (FromWater || !Running || Height>LowLimit) return false;
        FHitResult Far, Landing;
        if (!Trace(Far,Face+Forward*46+Up*(Height-4),Face+Up*(Height-4)) ||
            Far.GetComponent()!=Front.GetComponent() || (Far.ImpactNormal|Forward)<.9) return false;
        const double Depth = (Far.ImpactPoint-Face)|Forward;
        if (Depth>42 || Depth<4) return false;
        if (!Down(Landing,Face+Forward*(Depth+96)) || Landing.ImpactNormal.Z<.9 ||
            FMath::Abs(Landing.ImpactPoint.Z-Foot.Z)>10) return false;
        EndPos=Landing.ImpactPoint+Up*(Half+2);
        Choice=ETraverse::Vault;
        Duration=FMath::Clamp(FVector::Dist2D(StartPos,EndPos)/405.,.56,.74);
    }
    auto Capsule = FCollisionShape::MakeCapsule(Pawn->GetSimpleCollisionRadius(),Half);
    if (Game.World->OverlapBlockingTestByChannel(EndPos,FQuat::Identity,ECC_Pawn,Capsule,Params)) return false;
    Kind=Choice;
    WaterStart=FromWater;
    // Keep the real capsule clear of the support when gravity takes over.
    GripDistance=FMath::Max(31.,Pawn->GetSimpleCollisionRadius()+3.);
    Support=Front.GetComponent();
    Phase=0;
    Presses=0;
    IdleTime=0;
    Dropping=false;
    Slip=0;
    FVector Last=StartPos;
    for(int i=1;i<=16;++i)
    {
        FVector Next=Sample(i/16.);
        if (!Clear(Game,Last,Next)) {Kind=ETraverse::None;return false;}
        Last=Next;
    }
    Speed = FMath::Min(500.,Pawn->GetVelocity().Size2D());
    Game.Movement->StopMovementImmediately();
    Game.Movement->DisableMovement();
    Game.Player->SetIgnoreMoveInput(true);
    Game.Player->SetIgnoreLookInput(true);
    Game.Sound("PlayerCloth",.5f);
    return true;
}

FVector FTraversal::Sample(double T) const
{
    if (Kind==ETraverse::Vault)
    {
        // Keep the pivot over the rail even if Space was pressed very close to it.
        double D=(Edge-StartPos)|Forward;
        double X = T<.5 ? -D*(1-2*T) : ((EndPos-Edge)|Forward)*(2*T-1);
        return FVector(Edge.X,Edge.Y,FMath::Lerp(StartPos.Z,EndPos.Z,T)) + Forward*X +
            Up*((Height-62)*4*T*(1-T)) - (Up^Forward)*(23*FMath::Square(sin(UE_DOUBLE_PI*T)));
    }
    if (Kind==ETraverse::StepUp)
    {
        FVector Brace = Edge-Forward*36;
        FVector P = FMath::Lerp(StartPos,Brace,Smooth(T,0,.33));
        P=FMath::Lerp(P,EndPos,Smooth(T,.31,1));
        P.Z=FMath::Lerp(StartPos.Z,EndPos.Z,Smooth(T,.1,.97));
        return P;
    }
    const FVector Grip = Edge-Forward*GripDistance;
    FVector P=FMath::Lerp(StartPos,Grip,Smooth(T,0,.19));
    P=FMath::Lerp(P,EndPos,Smooth(T,WaterStart?.70:.52,1));
    const double Hang=FMath::Max(StartPos.Z+4,Edge.Z-87);
    const double Lift=WaterStart ? Smooth(T,Catch,.74) :
        .61*Smooth(T,Catch,.72)+.39*Smooth(T,.66,1);
    P.Z=FMath::Lerp(StartPos.Z,Hang+7,Smooth(T,0,.17))-7*Smooth(T,.17,Catch)
        +(EndPos.Z-Hang)*Lift;
    return P;
}

void FTraversal::AdvanceGrip(FFactoryGame &Game,double Dt)
{
    // Keep input separate from the smoothed pose so rapid taps are never lost.
    if (Hanging())
    {
        IdleTime+=Dt;
        if (Game.Hit(EKeys::C) || (WaterStart && Game.Held.Contains(EKeys::C)))
            Dropping=true;
        else if (Game.Hit(EKeys::SpaceBar))
        {
            ++Presses;
            IdleTime=0;
            Game.Sound("PlayerCloth",.48f,.81f+.07f*Presses);
        }
        else if (Presses && IdleTime>.85)
        {
            --Presses;
            IdleTime=.4;
        }
    }
    if (Dropping)
    {
        Phase=FMath::Max(0.,Phase-Dt*1.35);
        return;
    }
    const double Target=Presses==RequiredPresses ? 1. : Catch+.25*Presses/RequiredPresses;
    Phase=FMath::FInterpConstantTo(Phase,Target,Dt,Phase>Target ? .34 : 1./Duration);
}

void FTraversal::BeginSlip(FFactoryGame &Game)
{
    if (!Hanging()) return;
    Slip=UE_DOUBLE_SMALL_NUMBER;
    Game.Sound("PlayerCloth",.85f,.73f);
}

void FTraversal::Tick(FFactoryGame &Game,double Dt)
{
    double Old=Phase;
    if (Slip>0) Slip=FMath::Min(1.,Slip+Dt/.18);
    else if (Kind==ETraverse::PullUp) AdvanceGrip(Game,Dt);
    else Phase=FMath::Min(1.,Phase+Dt/Duration);
    FVector Next=Sample(Phase);
    if (!Support.IsValid() || !Clear(Game,Game.Pawn->GetActorLocation(),Next))
    {
        Stop(Game,true);
        return;
    }
    Game.Pawn->SetActorLocation(Next,false,nullptr,ETeleportType::TeleportPhysics);
    double Yaw=View.Yaw+FMath::FindDeltaAngleDegrees(View.Yaw,Forward.Rotation().Yaw)*Weight();
    double Pitch=Kind==ETraverse::PullUp ? 12.-48*Smooth(Phase,Catch,.62)+12*Smooth(Phase,.68,.9) : -28.;
    if (Kind==ETraverse::StepUp) Pitch=-28.-17*Smooth(Phase,0,.24)*(1-Smooth(Phase,.4,.7));
    Game.Player->SetControlRotation({FMath::Lerp(View.Pitch,Pitch,Weight()),Yaw,0});
    double HitTime=Kind==ETraverse::PullUp ? Contact : .31;
    if (Old<HitTime && Phase>=HitTime) Game.Sound("PlayerCloth",.7f,.79f);
    if (Phase>=1. || Slip>=1. || (Dropping && Phase<=0)) Stop(Game,false);
}

void FTraversal::Stop(FFactoryGame &Game,bool Aborted)
{
    if (!Active()) return;
    if (Aborted) Game.Pawn->SetActorLocation(StartPos,false,nullptr,ETeleportType::TeleportPhysics);
    Game.Player->SetControlRotation(View);
    Game.Player->SetIgnoreLookInput(false);
    Game.Player->SetIgnoreMoveInput(false);
    const bool BackInWater=WaterStart && (Aborted || Dropping || Slip>0);
    const bool Falling=!BackInWater && !Aborted && Slip>0;
    // The swimmer still owns the original move lock on release. Keep
    // gravity off and let swimming resume without a dry landing sound.
    if (!BackInWater) Game.Movement->SetMovementMode(Falling ? MOVE_Falling : MOVE_Walking);
    if (Falling)
        Game.Movement->Velocity=-Forward*86.-Up*125.;
    else if (!Aborted && !BackInWater)
    {
        if (Kind==ETraverse::Vault) Game.Movement->Velocity=Forward*Speed;
        Game.Sound("PlayerBoot",.63f,.91f);
    }
    Kind=ETraverse::None;
    Slip=0;
    Support.Reset();
}
