#include "FactoryGame.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

using namespace Factory;
namespace
{
struct FGaitSettings
{
    double Speed, Height, Drop, Stride, Volume, Hearing;
};
constexpr FGaitSettings Gaits[] = {
    {250, 0, 0, 89, .35, 500}, {500, 0, 0, 134, .72, 1500}, {115, 60, 59, 56, .15, 0}, {50, 36, 124, 38, .08, 0}};
} // namespace
void FFactoryGame::ChangeStance(EGait Desired)
{
    auto *Capsule = Pawn->GetCapsuleComponent();
    double Radius = Capsule->GetUnscaledCapsuleRadius();
    double Height = Gaits[int(Desired)].Height;
    Height = FMath::Max(Radius, Height > 0 ? Height : StandingHeight);
    double Delta = Height - Capsule->GetUnscaledCapsuleHalfHeight();
    FVector Position = Pawn->GetActorLocation();
    if (Delta > 0)
    {
        FVector Top = Position + FVector(0, 0, Height - Delta - Radius);
        if (World->SweepTestByChannel(Top, Top + FVector(0, 0, 2 * Delta), FQuat::Identity, ECC_Visibility,
                                      FCollisionShape::MakeSphere(Radius),
                                      FCollisionQueryParams(NAME_None, false, Pawn)))
            return;
    }
    if (Delta != 0)
    {
        Capsule->SetCapsuleHalfHeight(Height, true);
        Pawn->SetActorLocation(Position + FVector(0, 0, Delta), false, nullptr, ETeleportType::TeleportPhysics);
    }
    Gait = Desired;
}
void FFactoryGame::Locomotion(double Dt, bool Concealed)
{
    NoiseRadius = 0;
    if (Concealed)
    {
        StepDistance = 0;
        HoldTime = -1;
        return;
    }
    if (Hit(EKeys::C))
        HoldTime = 0;
    if (HoldTime >= 0)
    {
        if (!Held.Contains(EKeys::C))
        {
            Stance = Stance == EGait::Walk ? EGait::Sneak : EGait::Walk;
            HoldTime = -1;
        }
        else if ((HoldTime += Dt) >= .4 - 1e-8)
        {
            Stance = EGait::Crawl;
            HoldTime = -1;
        }
    }
    const bool Sprint = Held.Contains(EKeys::LeftShift) || Held.Contains(EKeys::RightShift);
    EGait Desired = Stance == EGait::Walk && Sprint && !bExhausted ? EGait::Sprint : Stance;
    if (Desired != Gait)
        ChangeStance(Desired);
    auto Settings = Gaits[int(Gait)];
    // Use the actual posture, including a blocked stand request under a low ceiling.
    // Shift changes the effort of the crawl, never the capsule or the sprint timer.
    const bool WorkshopCrawl = Gait == EGait::Crawl && Scenario == "Workshop";
    if (WorkshopCrawl)
    {
        Settings.Speed = Sprint ? 140 : 80;
        Settings.Volume = Sprint ? .54 : .12;
        Settings.Hearing = Sprint ? 700 : 0;
        // A running stride must not delay the first hand contact after dropping low.
        if (StepDistance > Settings.Stride) StepDistance = 0;
    }
    Movement->MaxWalkSpeed = Settings.Speed;
    if (EyeDrop != Settings.Drop || Settings.Height)
    {
        EyeDrop += FMath::Clamp(Settings.Drop - EyeDrop, -StanceSpeed * Dt, StanceSpeed * Dt);
        double Offset = StandingHeight - Pawn->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        Camera->GetAttachParent()->SetRelativeLocation(MeshOrigin + FVector(0, 0, Offset - EyeDrop));
    }
    double Speed = Pawn->GetVelocity().Size2D();
    if (Speed < 3 || !Movement->IsMovingOnGround())
    {
        StepDistance = 0;
        return;
    }
    if (StepDistance <= 0)
    {
        bLeftStep = !bLeftStep;
        Sound(Gait == EGait::Crawl ? "PlayerCloth" : "PlayerBoot", Settings.Volume, bLeftStep ? .95f : 1.04f);
        // Carry the fractional frame forward so the sound keeps pace with the rig.
        StepDistance = Settings.Stride + (WorkshopCrawl ? StepDistance : 0);
    }
    StepDistance -= Speed * Dt;
    NoiseRadius = Settings.Hearing;
}
