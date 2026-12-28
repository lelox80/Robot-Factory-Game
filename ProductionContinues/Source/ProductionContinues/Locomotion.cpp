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
    // Only commit the stance change after the existing headroom sweep succeeds.
    // Keep retrying while both keys are held, even when Shift was pressed first.
    if (Stance != EGait::Walk && Sprint && Held.Contains(EKeys::W) &&
        !Held.Contains(EKeys::C) && !bExhausted)
    {
        ChangeStance(EGait::Sprint);
        if (Gait == EGait::Sprint)
            Stance = EGait::Walk;
    }
    EGait Desired = Stance == EGait::Walk && Sprint && !bExhausted ? EGait::Sprint : Stance;
    if (Desired != Gait)
        ChangeStance(Desired);
    const auto &Settings = Gaits[int(Gait)];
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
        StepDistance = Settings.Stride;
    }
    StepDistance -= Speed * Dt;
    NoiseRadius = Settings.Hearing;
}
