#include "OpeningLamp.h"
#include "FactoryGame.h"
#include "CollisionQueryParams.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
TAutoConsoleVariable<float> LampScatter(TEXT("thalos.Lamp.Scatter"), 3.65f,
    TEXT("Flashlight scattering in the map's volumetric fog. Zero keeps surface lighting only."));
TAutoConsoleVariable<float> LampLagMs(TEXT("thalos.Lamp.LagMs"), 52.f,
    TEXT("Hand response time in milliseconds. Zero locks aim to the camera."));

// Integrate an exponential response over a moving target, not a series of
// end-of-frame steps. A turn at constant speed keeps the same lead at 30/90 Hz.
FQuat FollowLamp(const FQuat &Aim, const FQuat &From, const FQuat &To, double Dt)
{
    const double Tau = .001 * FMath::Clamp(LampLagMs.GetValueOnGameThread(), 0.f, 150.f);
    if (Tau <= 0.) return To;
    if (Dt <= 0.) return Aim;
    const double Step = Dt / Tau;
    const double Weight = 1. - FMath::Exp(-Step);
    const double Mid = Step < .001 ? .5 : 1. / Weight - 1. / Step;
    const FQuat Result = FQuat::Slerp(Aim, FQuat::Slerp(From, To, Mid), Weight);
    // Keep the edge of the beam in sight even during a very fast turn.
    const double Limit = FMath::DegreesToRadians(11.);
    const double Angle = Result.AngularDistance(To);
    return Angle > Limit ? FQuat::Slerp(To, Result, Limit / Angle) : Result;
}
}

void FOpeningLamp::Setup(FFactoryGame &Game)
{
    Camera = Game.Camera;
    USpotLightComponent *Light = Game.Pawn->FindComponentByClass<USpotLightComponent>();
    if (!Light)
    {
        Light = NewObject<USpotLightComponent>(Game.Pawn, NAME_None, RF_Transient);
        Light->SetupAttachment(Game.Camera);
        Light->RegisterComponent();
    }
    Beam = Light;
    Reset();
    Light->SetMobility(EComponentMobility::Movable);
    Light->AttachToComponent(Game.Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Light->SetAbsolute(false, true, true);
    Light->SetCastShadows(true);
    Light->SetCastVolumetricShadow(true);
    Light->SetSourceRadius(1.7f);
    Light->SetLightColor(FLinearColor(1.f, .873f, .704f));
    Light->SetAttenuationRadius(1470.f);
    Light->SetInnerConeAngle(7.5f);
    Light->SetOuterConeAngle(21.5f);
    // Match Gate 03's bounded falloff so a close note or fuse doesn't blow out.
    Light->SetUseInverseSquaredFalloff(false);
    Light->SetLightFalloffExponent(2.4f);
    Light->SetIntensity(4.25f);
    Light->SetVolumetricScatteringIntensity(FMath::Clamp(LampScatter.GetValueOnGameThread(), 0.f, 10.f));
}

void FOpeningLamp::Reset()
{
    if (Beam.IsValid()) Beam->SetVisibility(false);
    bTracking = false;
    Lag = 0;
}

bool FOpeningLamp::Ready() const
{
    return Camera.IsValid() && Beam.IsValid() && Beam->IsRegistered() &&
        Beam->GetAttachParent() == Camera.Get() && Beam->CastShadows && Beam->bCastVolumetricShadow &&
        Beam->VolumetricScatteringIntensity > 0;
}

void FOpeningLamp::Tick(double Dt)
{
    if (!Camera.IsValid() || !Beam.IsValid() || !Beam->IsVisible())
    {
        bTracking = false;
        Lag = 0;
        return;
    }

    // Use the character camera even if a third-person inspection camera is active.
    const FVector Eye = Camera->GetComponentLocation();
    const FQuat View = Camera->GetComponentQuat();
    FVector Grip(10, 25, -19);
    // Pull the hand back at walls, door frames and shelves instead of leaking
    // light through them. Only trace the short distance from eye to emitter.
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(OpeningLamp), false, Beam->GetOwner());
    if (Camera->GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + View.RotateVector(Grip), ECC_Visibility, Query))
        Grip *= FMath::Max(0., double(Hit.Time) - .13);
    Beam->SetRelativeLocation(Grip);

    // The offset beam crosses the centre of view at working distance.
    const FQuat Target = View * (FVector(465, 0, 0) - Grip).ToOrientationQuat();
    const bool bCut = !bTracking || FVector::DistSquared(Eye, LastEye) > 160. * 160.;
    Aim = bCut ? Target : FollowLamp(Aim, LastTarget, Target, Dt);
    LastEye = Eye;
    LastTarget = Target;
    bTracking = true;
    Lag = FMath::RadiansToDegrees(Aim.AngularDistance(Target));
    Beam->SetWorldRotation(Aim);

    // The fog grid reuses previous frames. Reduce only in-air scattering
    // during quick sweeps to limit afterimages without dimming the target.
    const float Scatter = FMath::Clamp(LampScatter.GetValueOnGameThread(), 0.f, 10.f);
    Beam->SetVolumetricScatteringIntensity(Scatter * float(1. - .43 * FMath::SmoothStep(4., 11., Lag)));
}
