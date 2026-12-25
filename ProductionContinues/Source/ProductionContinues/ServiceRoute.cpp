#include "Arrival.h"
#include "Engine/World.h"

using namespace Factory;

void FArrival::Lock()
{
    if (bLocked)
        return;
    if (Worker.Rig.Third) Worker.Rig.Toggle();
    bLocked = true;
    Player->SetIgnoreMoveInput(true);
    Player->SetIgnoreLookInput(true);
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Pawn->SetActorEnableCollision(false);
}
void FArrival::Unlock()
{
    if (!bLocked)
        return;
    Climb = -1;
    bLocked = false;
    Pawn->SetActorEnableCollision(true);
    Movement->SetMovementMode(MOVE_Walking);
    Player->SetIgnoreMoveInput(false);
    Player->SetIgnoreLookInput(false);
}
void FArrival::ResetRoute()
{
    ResetPlayerActions();
    Unlock();
    Player->PlayerCameraManager->StopCameraFade();
    Field.Reset(true);
    ClearPractice();
    RestoreVitals();
    bReleased = bDown = bActive = bEscaped = bFailed = false;
    Drop = Rescue.Remaining = Evade = -1;
    Clock = 0;
    Ramp(0);
    Part("BridgeFloor")->SetActorEnableCollision(true);
    Machine(0);
    Move("Guard", {1752, -1200, 262});
    Hide("Release", true);
    Ladder(232);
}
void FArrival::Release()
{
    bReleased = true;
    Move("Guard", {1752, -1090, 262});
    Sound("Release", .4f);
    NextRattle = Time + 1.1;
}
void FArrival::Ladder(double Bottom)
{
    Move("Ladder", {1805, -1200, Bottom});
    Move("LadderBlock", {1806, -1200, Bottom + 123});
    Move("Latch", {1792, -1200, Bottom + 30});
}
bool FArrival::Strike(FVector Point)
{
    if (!bReleased || Drop >= 0 || bDown || Point.X < 1786 || Point.X > 1825 || FMath::Abs(Point.Y + 1200) > 48 ||
        Point.Z < 225 || Point.Z > 426)
        return false;
    Drop = 0;
    Sound("Rattle", .85f);
    Hide("Release", true);
    return true;
}
void FArrival::ClimbStep(double Dt)
{
    double Previous = Climb;
    Climb += Dt;
    if (int(Climb / .4) != int(Previous / .4) && Climb >= .4 && Climb < 2.95)
        Sound("Rung", .44f);
    double Align = Smooth(Climb, 0, .49), Rise = Smooth(Climb, .35, 2.95);
    double Step = Smooth(Climb, 2.63, 3.55), Turn = Smooth(Climb, 2.85, 3.65);
    FVector Base = FMath::Lerp(Origin, FVector(1743, -1200, 99), Align);
    double Sway = sin(Climb * 7.85) * sin(Rise * UE_DOUBLE_PI);
    Pawn->SetActorLocation(Base + FVector(197 * Step, 3 * Sway, 420 * Rise + 7 * Sway), false, nullptr,
                           ETeleportType::TeleportPhysics);
    Player->SetControlRotation({InitialView.Pitch * (1 - Align) + 24 * (Align - Step) + 8 * Turn,
                                InitialView.Yaw * (1 - Align) - 90 * Turn, 0});
    if (Climb >= 3.65)
    {
        Unlock();
        Place({1940, -1200, 520}, -90);
    }
}
FString FArrival::Route(double Dt, FVector Pos)
{
    if (Climb >= 0)
        ClimbStep(Dt);
    else if (bActive)
        UpdateLine(Dt);
    else if (!Worker.Rig.Traverse.Active() && Pos.Z > 710 && Pos.Z < 960 && Pos.X > 3160 && Pos.X < 3410 && FMath::Abs(Pos.Y + 1940) < 106)
        StartFall(Eye, View);
    else if (Drop >= 0)
    {
        Drop = FMath::Min(1., Drop + Dt / .95);
        Ladder(232 - 228 * FMath::Min(1., FMath::Square(Drop / .84)) +
               9 * sin(UE_DOUBLE_PI * Smooth(Drop, .84, 1)));
        if (Drop >= 1)
        {
            bDown = true;
            Drop = -1;
        }
    }
    else if (!bReleased)
    {
        // The two nearest staff lockers start at |Y|=120 cm.
        if (!Hiding.bHidden && Hiding.Transition<0 && Pos.X > 3070 && FMath::Abs(Pos.Y) < 115 && Pos.Z < 225)
            Release();
    }
    else if (bDown && !Movement->IsFalling() && !Worker.Rig.Traverse.Active() && Pos.X > 1550 && Pos.X < 1805 && FMath::Abs(Pos.Y + 1200) < 105 && Pos.Z < 185 && Forward.X > .38 && !Field.Busy())
    {
        if (Hit(EKeys::E))
        {
            Lock();
            Origin = Pos;
            InitialView = Player->GetControlRotation();
            Climb = 0;
            Sound("Rung");
        }
        return TEXT("E");
    }
    return {};
}
void FArrival::DebugRoute(FName Command)
{
    ResetRoute();
    Supply();
    bEntered = true;
    Phase = EGate::Closed;
    Hide("Watch", true);
    Gate = 0;
    MovePair("Gate", 0, 0);
    SetCarts(true);
    Door = 1;
    MovePair("Door", 2100, 158);
    bOpen = false;
    if (Command == "inspection")
    {
        Place({2970, 0, 101}, 0);
        return;
    }
    Release();
    if (Command == "throw")
    {
        Place({1400, -919, 100}, -85);
        Player->SetControlRotation({-39, -85, 0});
        return;
    }
    if (Command == "lower")
    {
        Place({1620, -1200, 101}, 0);
        Strike({1793, -1200, 262});
        return;
    }
    bDown = true;
    Ladder(4);
    Place({2320, -1940, 844}, 0);
    if (Command != "bridge")
        StartFall({3160, -1940, 911}, FRotator::ZeroRotator, Command == "belt");
}
