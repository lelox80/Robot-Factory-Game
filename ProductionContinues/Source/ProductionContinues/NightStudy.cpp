#include "Arrival.h"
#include "Components/SpotLightComponent.h"
#include "NightDust.h"
#include "UnrealClient.h"

void FArrival::SetupNight()
{
    Factory::InstallNightDust(World);
    // Use the same character light as Workshop. No per-frame transform or second flashlight.
    USpotLightComponent *Lamp = Pawn->FindComponentByClass<USpotLightComponent>();
    if (!Lamp)
    {
        Lamp = NewObject<USpotLightComponent>(Pawn);
        Lamp->SetupAttachment(Camera);
        Lamp->RegisterComponent();
    }
    Lamp->AttachToComponent(Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Lamp->SetRelativeLocation(FVector(8, 8, -8));
    Lamp->SetLightColor(FLinearColor(1.f,.84f,.63f));
    Lamp->SetAttenuationRadius(1150);
    Lamp->SetInnerConeAngle(8);
    Lamp->SetOuterConeAngle(24);
    Lamp->SetCastShadows(true);
    Lamp->SetVolumetricScatteringIntensity(.15f);
    // Bounded falloff keeps paint and small labels legible at arm's length.
    Lamp->SetUseInverseSquaredFalloff(false);
    Lamp->SetLightFalloffExponent(2.1f);
    Lamp->SetIntensity(4.1f);
    Torch = Lamp;
}

FString FArrival::MenuValue(FName Command) const
{
    if (Command == "torch") return Torch.IsValid() && Torch->IsVisible() ? TEXT("On") : TEXT("Off");
    return Worker.Value(Command);
}

void FArrival::Visit(FName Anchor)
{
    if (!Bindings().Contains(Anchor)) return;
    DebugRoute("inspection");
    if (Anchor == "ViewPress" || Anchor == "ViewAisle")
    {
        // Continue production with the same controller used after escaping the belt.
        bEscaped = bActive = true;
        Clock = 12.35;
        Release();
    }
    const auto *Marker = Part(Anchor);
    Place(Marker->GetActorLocation(), Marker->GetActorRotation().Yaw);
    Player->SetControlRotation(Marker->GetActorRotation());
}

#if !UE_BUILD_SHIPPING
void FArrival::ReviewStep()
{
    ++ReviewFrame;
    auto Shot = [](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Night-")) + Name, false, false);
    };
    switch (ReviewFrame)
    {
    case 105: Shot(TEXT("Gate")); break;
    case 112: Action("call"); break;
    case 155: Shot(TEXT("Call")); break;
    case 160: Visit("ViewStaff"); break;
    case 210: Shot(TEXT("Staff")); break;
    case 215: Action("torch"); break;
    case 250: Shot(TEXT("Torch")); break;
    case 256: Action("torch"); Visit("ViewPress"); break;
    case 302: Shot(TEXT("Press")); break;
    case 315: Visit("ViewAisle"); break;
    case 368: Shot(TEXT("Aisle")); break;
    case 380: Action("bridge"); break;
    case 427: Shot(TEXT("Bridge")); break;
    case 437: Action("throw"); break;
    case 442: Player->SetControlRotation({22,-30,0}); break;
    case 485: Shot(TEXT("Stairs")); break;
    case 491: Action("reset"); break;
    case 499: Player->SetControlRotation({45,-96,0}); break;
    case 553: Shot(TEXT("Sky")); break;
    case 559: Player->SetControlRotation({89,-96,0}); break;
    case 614: Shot(TEXT("Zenith")); break;
    case 621: Player->SetControlRotation({29,-36,0}); break;
    case 678: Shot(TEXT("Pipes")); break;
    case 690:
        UE_LOG(LogTemp,Display,TEXT("Night review finished"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        break;
    }
}
#endif
