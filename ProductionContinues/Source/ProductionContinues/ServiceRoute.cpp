#include "Arrival.h"
#include "Engine/World.h"

using namespace Factory;

void FArrival::Lock()
{
    if (bLocked)
        return;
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
    Unlock();
    Player->PlayerCameraManager->StopCameraFade();
    ResetStone();
    bReleased = bDown = bActive = bEscaped = bFailed = false;
    Drop = Window = Evade = -1;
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
    else if (Pos.Z > 710 && Pos.Z < 960 && Pos.X > 3160 && Pos.X < 3410 && FMath::Abs(Pos.Y + 1940) < 106)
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
        if (Pos.X > 3070 && FMath::Abs(Pos.Y) < 156 && Pos.Z < 225)
            Release();
    }
    else if (!bDown)
        return ThrowStone(Dt);
    else if (Pos.X > 1550 && Pos.X < 1805 && FMath::Abs(Pos.Y + 1200) < 105 && Pos.Z < 185 && Forward.X > .38)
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
    Hide("Stone", true);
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
void FArrival::Preview(const TArray<FVector> &Points)
{
    int Count = FMath::Clamp(Points.Num() - 1, 0, 32);
    for (int i = 0; i < Count; ++i)
    {
        FName Name = Indexed(TEXT("Arc"), i);
        int Index = FMath::RoundHalfToEven(double(i + 1) * (Points.Num() - 1) / Count);
        Move(Name, Points[Index]);
        Part(Name)->SetActorScale3D(FVector(i == Count - 1 ? .064 : .024));
        Hide(Name, false);
    }
    for (int i = Count; i < Visible; ++i)
        Hide(Indexed(TEXT("Arc"), i), true);
    Visible = Count;
}
void FArrival::ResetStone()
{
    Flight.Reset();
    Preview(Flight);
    bHeld = false;
    Recover = -1;
    Hide("Stone", false);
    Part("Stone")->SetActorScale3D(StoneScale);
    Part("Stone")->SetActorLocationAndRotation(StoneSpawn, FRotator::ZeroRotator);
}
FString FArrival::ThrowStone(double Dt)
{
    auto *Stone = Part("Stone");
    constexpr double Step = 1. / 35;
    if (!Flight.IsEmpty())
    {
        Progress = FMath::Min(Progress + Dt / Step, double(Flight.Num() - 1));
        int Index = FMath::Min(int(Progress), Flight.Num() - 2);
        FVector Point = FMath::Lerp(Flight[Index], Flight[Index + 1], Progress - Index);
        double Spin = Progress * 17;
        Stone->SetActorLocationAndRotation(Point, FRotator(Spin, Spin * .43, 0));
        if (Progress >= Flight.Num() - 1)
        {
            Flight.Reset();
            Sound("Impact");
            if (Strike(Point))
                Hide("Stone", true);
            else
                Recover = Time + .75;
        }
        return {};
    }
    if (Recover >= 0)
    {
        if (Time >= Recover)
            ResetStone();
        return {};
    }
    if (!bHeld)
    {
        FVector Offset = StoneSpawn - Eye;
        if (Offset.Size() > 221 || (Offset | Forward) < .953 * Offset.Size())
            return {};
        if (Hit(EKeys::E))
        {
            bHeld = true;
            Sound("Impact", .22f);
            Stone->SetActorScale3D(StoneScale * .56);
        }
        return TEXT("E");
    }
    bool Aiming = Held.Contains(EKeys::RightMouseButton);
    FVector Hand = Eye + View.RotateVector(Aiming ? FVector(43, 10, -12) : FVector(43, 19, -14));
    Stone->SetActorLocationAndRotation(Hand, View);
    if (!Aiming)
    {
        Preview({});
        return TEXT("RMT");
    }

    // The flight uses the exact sweep samples displayed while aiming.
    FCollisionQueryParams Params(NAME_None, false, Pawn);
    Params.AddIgnoredActor(Stone);
    TArray<FVector> Path;
    Path.Reserve(96);
    for (int i = 0; i < 96; ++i)
    {
        double T = Step * i;
        FVector Point = Hand + Forward * (1100 * T) - FVector(0, 0, 490 * T * T);
        FHitResult Contact;
        if (World->SweepSingleByChannel(Contact, i ? Path.Last() : Eye, Point, FQuat::Identity, ECC_Visibility,
                                        FCollisionShape::MakeSphere(6), Params))
        {
            if (i == 0)
                Path.Add(Eye);
            Path.Add(Contact.Location);
            break;
        }
        Path.Add(Point);
    }
    if (Hit(EKeys::LeftMouseButton))
    {
        Flight = MoveTemp(Path);
        Progress = 0;
        bHeld = false;
        Stone->SetActorScale3D(StoneScale * .82);
        Sound("Cast");
        Preview({});
        return {};
    }
    Preview(Path);
    return TEXT("LMT");
}
