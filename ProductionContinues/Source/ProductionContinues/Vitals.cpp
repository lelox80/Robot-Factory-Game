#include "FactoryGame.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

void FFactoryGame::SetupVitals()
{
    // Keep the template character's fixed-tick drain and recharge as the only sprint clock.
    Recovering = FindFProperty<FBoolProperty>(Pawn->GetClass(), TEXT("Recovering"));
    WantsSprint = FindFProperty<FBoolProperty>(Pawn->GetClass(), TEXT("Wants to Sprint"));
    Meter = FindFProperty<FNumericProperty>(Pawn->GetClass(), TEXT("Sprint Meter"));
    if (Meter.IsValid() && !Meter->IsFloatingPoint())
        Meter.Reset();
    if (SprintCapacity>0 && Meter.IsValid())
    {
        auto *Duration=FindFProperty<FNumericProperty>(Pawn->GetClass(),TEXT("Sprint Time"));
        if (Duration && Duration->IsFloatingPoint())
        {
            Duration->SetFloatingPointPropertyValue(Duration->ContainerPtrToValuePtr<void>(Pawn),SprintCapacity);
            Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn),SprintCapacity);
        }
    }
    TArray<UUserWidget *> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(Pawn, Widgets, UUserWidget::StaticClass(), true);
    for (UUserWidget *Widget : Widgets)
        if (Widget->GetClass()->GetName() == TEXT("UI_Horror_C"))
            Widget->SetVisibility(ESlateVisibility::Collapsed); // Includes the separate gold border.
    LoadSounds(TEXT("Kits/Field"), {"Pulse"});
    if (Breaths.IsEmpty())
    {
        LoadSounds(TEXT("Kits/Field"), {"Pant0", "Pant1"});
        Breaths={"Pant0","Pant1"};
    }
    if (auto *Base = Asset<UMaterialInterface>(TEXT("/Game/Kits/Field/M_Vitals")))
        VitalsFX.Reset(UMaterialInstanceDynamic::Create(Base, Camera));
    if (!bLineOnly)
    {
        Rows.Add({TEXT("Vitals"), EKeys::H, TEXT("Inflict critical injury"), "hurt"});
        Rows.Add({TEXT("Vitals"), EKeys::J, TEXT("Restore health"), "heal"});
        Rows.Add({TEXT("Vitals"), EKeys::K, TEXT("Drain stamina"), "exhaust"});
    }
}
void FFactoryGame::RestoreVitals()
{
    Health = 100;
    NextBeat = NextBreath = 0;
    bExhausted = false;
    if (Meter.IsValid())
        Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn), SprintCapacity>0 ? SprintCapacity : 1.);
    if (Recovering.IsValid())
        Recovering->SetPropertyValue_InContainer(Pawn, false);
    if (VitalsFX.IsValid())
        Camera->RemoveBlendable(VitalsFX.Get());
    Fatigue = Wound = 0;
}
void FFactoryGame::UpdateVitals(double Dt)
{
    if (WantsSprint.IsValid() && !bLineOnly)
        WantsSprint->SetPropertyValue_InContainer(Pawn, !bBuilderGodMode && Gait == Factory::EGait::Sprint &&
            !Player->IsMoveInputIgnored() && Pawn->GetVelocity().Size2D() > 5 && !bOpen);

    // The pawn also owns a fixed-tick sprint timer. Keep its reserve full without changing its duration.
    if (bBuilderGodMode)
    {
        if (Meter.IsValid())
            Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn), SprintCapacity);
        if (Recovering.IsValid())
            Recovering->SetPropertyValue_InContainer(Pawn, false);
    }

    // Latch only on depletion. A partially used meter never triggers blur.
    bExhausted = Recovering.IsValid() && Recovering->GetPropertyValue_InContainer(Pawn);
    const bool Critical = Health <= 20 && !HasDied();
    if (Critical && Time >= NextBeat)
    {
        Sound("Pulse", .66f);
        NextBeat = Time + .61;
    }
    if (bExhausted && !HasDied() && Time >= NextBreath)
    {
        const FName Take=Breaths[BreathIndex];
        auto *Clip=Sounds.FindRef(Take);
        const float Pitch=BreathIndex%2 ? .98f : 1.02f;
        Sound(Take,.94f,Pitch);
        NextBreath=Time+(Clip ? Clip->GetDuration()/Pitch : 1.5)+.035;
        BreathIndex=(BreathIndex+1)%Breaths.Num();
    }
    const bool WasActive = Wound > 0 || Fatigue > 0;
    const double Pulse = Critical ? .16 * Factory::Smooth(NextBeat - Time, .36, .61) : 0;
    const double Target = HasDied() ? 0 : .83 * Factory::Smooth(45 - Health, 0, 38) + Pulse;
    Wound = FMath::FInterpConstantTo(Wound, Target, Dt, 1.8);
    Fatigue = FMath::FInterpConstantTo(Fatigue, bExhausted && !HasDied() ? 1. : 0., Dt, bExhausted ? 2. : 1.2);
    if (!VitalsFX.IsValid())
        return;
    if (Wound > 0 || Fatigue > 0)
    {
        VitalsFX->SetScalarParameterValue("Wound", Wound);
        VitalsFX->SetScalarParameterValue("Fatigue", Fatigue);
        if (!WasActive)
            Camera->AddOrUpdateBlendable(VitalsFX.Get(), 1);
    }
    else if (WasActive)
        Camera->RemoveBlendable(VitalsFX.Get());
}
