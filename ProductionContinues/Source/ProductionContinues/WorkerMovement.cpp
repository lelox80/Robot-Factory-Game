#include "WorkerMovement.h"
#include "FactoryGame.h"
#include "Components/SpotLightComponent.h"
#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
using namespace Factory;

void FWorkerMovement::Setup(FFactoryGame &Game)
{
    G = &Game;
    G->StanceSpeed = 310.;
    // Both template fields are measured in seconds, including the live meter.
    auto *Duration = FindFProperty<FNumericProperty>(G->Pawn->GetClass(), TEXT("Sprint Time"));
    if (Duration && Duration->IsFloatingPoint())
        G->SprintCapacity = 1.25*Duration->GetFloatingPointPropertyValue(Duration->ContainerPtrToValuePtr<void>(G->Pawn));
    G->LoadSounds(TEXT("Kits/Worker"),{"Breath0","Breath1","Breath2","Breath3"});
    G->Breaths={"Breath3","Breath1","Breath2","Breath0"};
    Light = G->Pawn->FindComponentByClass<USpotLightComponent>();
    if (!G->Rows.ContainsByPredicate([](const auto &Row){ return Row.Action=="torch"; }))
        G->Rows.Add({TEXT("Movement"), EKeys::L, TEXT("Flashlight"), "torch"});
    G->Rows.Add({TEXT("Movement"), EKeys::U, TEXT("Jump height"), "jumpHeight"});
    G->Rows.Add({TEXT("Movement"), EKeys::Z, TEXT("Pull-up key presses"), "pullPresses"});
    G->Rows.Add({TEXT("Movement"), EKeys::V, TEXT("Third-person camera"), "orbit"});
    G->Rows.Add({TEXT("Movement"), EKeys::O, TEXT("Camera motion"), "bob"});
    G->Rows.Add({TEXT("Movement"), EKeys::Y, TEXT("Slow motion"), "slow"});
    G->Rows.Add({TEXT("Movement"), EKeys::I, TEXT("Capsule and stance"), "capsule"});
    G->Rows.Add({TEXT("Movement"), EKeys::M, TEXT("Movement speed"), "pace"});
    G->Rows.Add({TEXT("Movement"), EKeys::N, TEXT("Animation preview"), "preview"});
    Rig.Setup(Game);
}
void FWorkerMovement::RefillSprint()
{
    if (G && G->Meter.IsValid())
        G->Meter->SetFloatingPointPropertyValue(G->Meter->ContainerPtrToValuePtr<void>(G->Pawn), G->SprintCapacity);
}
void FWorkerMovement::UpdateGripEnergy(double Dt)
{
    auto &Move=Rig.Traverse;
    if (!G->Meter.IsValid() || Move.Kind!=ETraverse::PullUp || Move.Slip>0) return;
    // The pawn's sprint timer recharges whenever movement is locked. Discard that
    // recharge during traversal. Only time spent hanging costs additional energy.
    void *Data=G->Meter->ContainerPtrToValuePtr<void>(G->Pawn);
    GripEnergy=FMath::Min(GripEnergy,G->Meter->GetFloatingPointPropertyValue(Data));
    if (Move.Hanging())
    {
        GripEnergy=FMath::Max(0.,GripEnergy-Dt*G->SprintCapacity/6.);
        if (GripEnergy<=0)
        {
            if (G->Recovering.IsValid()) G->Recovering->SetPropertyValue_InContainer(G->Pawn,true);
            Move.BeginSlip(*G);
        }
    }
    G->Meter->SetFloatingPointPropertyValue(Data,GripEnergy);
}
FString FWorkerMovement::Value(FName Command) const
{
    if (Command == "torch") return Light.IsValid() && Light->IsVisible() ? TEXT("On") : TEXT("Off");
    if (Command == "jumpHeight") return FString::Printf(TEXT("%.0f cm"), JumpHeight);
    if (Command == "pullPresses") return FString::FromInt(Rig.Traverse.RequiredPresses);
    if (Command == "orbit") return Rig.Third ? TEXT("On") : TEXT("Off");
    if (Command == "capsule") return bDebug ? TEXT("On") : TEXT("Off");
    if (Command == "slow") return bSlow ? TEXT("25 %") : TEXT("Off");
    if (Command == "bob" || Command == "pace") return FString::Printf(TEXT("%.0f %%"),100*(Command=="bob"?Bob:Rate));
    if (Command == "preview") return Rig.PreviewName();
    return TEXT("›");
}
bool FWorkerMovement::Action(FName Command)
{
    if (!G) return false;
    if (Command == "torch" && Light.IsValid()) Light->ToggleVisibility();
    else if (Command == "orbit") Rig.Toggle();
    else if (Command == "preview") Rig.NextPreview();
    else if (Command == "bob") Bob = Bob == 1 ? .5 : Bob == .5 ? 0 : 1;
    else if (Command == "pace") Rate = Rate == 1 ? .65 : Rate == .65 ? 1.25 : 1;
    else if (Command == "capsule") bDebug = !bDebug;
    else if (Command == "slow")
    {
        bSlow = !bSlow;
        UGameplayStatics::SetGlobalTimeDilation(G->World, bSlow ? .25 : 1.);
    }
    else if (Command == "pullPresses")
    {
        int32 &Count=Rig.Traverse.RequiredPresses;
        Count=Count==4 ? 6 : Count==6 ? 2 : 4;
    }
    else if (Command == "jumpHeight") JumpHeight = JumpHeight == 80 ? 70 : JumpHeight == 70 ? 50 : 80;
    else return false;
    return true;
}
void FWorkerMovement::Update(double Dt, bool Concealed, bool Drill)
{
    if (!G) return;
    if (G->Hit(EKeys::L)) Action("torch");
    if (Rig.Traverse.Active())
    {
        UpdateGripEnergy(Dt);
        Rig.Traverse.Tick(*G, Dt);
        G->NoiseRadius = Rig.Traverse.Hanging() && !G->Hit(EKeys::SpaceBar) ? 0 : 550;
        if (!Rig.Traverse.Active() && G->Movement->IsMovingOnGround()) Landing = .24;
        return;
    }
    if (G->Hit(EKeys::V) && !Concealed) Action("orbit");
    auto *Move = G->Movement;
    if (!Concealed) Move->MaxWalkSpeed *= Rate;
    const bool Ground = Move->IsMovingOnGround();
    if (Ground && G->CurrentGait()==EGait::Sprint && (Move->Velocity | G->Pawn->GetActorForwardVector())>300)
        RunUntil = G->Time+.16;
    Landing = FMath::Max(0., Landing - Dt);
    if (Concealed) { Landing = DownSpeed = 0; return; }
    if (Ground && DownSpeed > 130)
    {
        Landing = .24;
        G->Sound("PlayerBoot", DownSpeed > 440 ? 1.f : .78f, DownSpeed > 440 ? .68f : .84f);
    }
    DownSpeed = Move->IsFalling() ? -Move->Velocity.Z : 0.;
    if (Landing > 0) G->NoiseRadius = FMath::Max(1000., G->NoiseRadius);
    if (!Ground || G->bOpen || Drill || !G->Hit(EKeys::SpaceBar) ||
        G->Player->IsMoveInputIgnored() || G->Hit(EKeys::E) || G->Held.Contains(EKeys::C) ||
        (G->CurrentGait() != EGait::Walk && G->CurrentGait() != EGait::Sprint)) return;
    TryJump(false);
}
bool FWorkerMovement::TryJump(bool FromWater)
{
    if (!G || G->bExhausted || Rig.Traverse.Active()) return false;
    const double Cost = G->SprintCapacity * .12;
    void *Data = G->Meter.IsValid() ? G->Meter->ContainerPtrToValuePtr<void>(G->Pawn) : nullptr;
    const double Energy = Data ? G->Meter->GetFloatingPointPropertyValue(Data) : 0.;
    if (Data && Energy < Cost) return false;
    const bool Run = !FromWater && G->CurrentGait()==EGait::Sprint && G->Time<=RunUntil;
    const bool Climb = !G->Field.Busy() && Rig.Ready() && Rig.Traverse.Start(*G,JumpHeight,Run,FromWater);
    // At the surface, Space also means rise. A missed grab must cost
    // nothing and must never launch a swimmer into the air.
    if (FromWater && !Climb) return false;
    if (Data)
    {
        GripEnergy=Energy-Cost;
        G->Meter->SetFloatingPointPropertyValue(Data, GripEnergy);
    }
    if (Climb)
    {
        Landing = 0;
        return true;
    }
    // The inherited horror pawn disables native jump input. Keep Space owned by the active scenario.
    G->Pawn->LaunchCharacter(FVector(0,0,FMath::Sqrt(2 * FMath::Abs(G->Movement->GetGravityZ()) * JumpHeight)),false,true);
    G->Sound("PlayerCloth", .38f);
    return true;
}
void FWorkerMovement::Animate(double Dt, bool Concealed)
{
    if (!G) return;
    Rig.Update(Dt, Concealed, Landing, Bob);
    if (bDebug)
    {
        auto *Capsule = G->Pawn->GetCapsuleComponent();
        double H = Capsule->GetScaledCapsuleHalfHeight();
        DrawDebugCapsule(G->World,G->Pawn->GetActorLocation(),H,Capsule->GetScaledCapsuleRadius(),
                         FQuat::Identity,FColor::Cyan,false,0,0,1.3f);
        const TCHAR *Names[] = {TEXT("Walk"),TEXT("Sprint"),TEXT("Sneak"),TEXT("Crawl")};
        DrawDebugString(G->World,FVector(0,0,H+12),Rig.Traverse.Active()?Rig.Traverse.Name():
                        G->Movement->IsFalling()?TEXT("Airborne"):Names[int(G->CurrentGait())],
                        G->Pawn,FColor::White,0,true);
    }
}
