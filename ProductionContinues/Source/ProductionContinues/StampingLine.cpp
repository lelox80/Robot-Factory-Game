#include "Arrival.h"

using namespace Factory;
namespace
{
const FVector Pivot(3040, -1940, 744);
constexpr double FirstStop = 6.05, Cycle = 4.3, Dwell = 1.32, Touchdown = 5.36;
constexpr double SecondStop = FirstStop + Cycle, WindowStart = SecondStop - 2.15, WindowEnd = SecondStop - .18;
constexpr double PressX = 4580, BeltY = -1940, BeltZ = -426;

// Integrate the acceleration and braking ramps between successive stops.
double Feed(double T)
{
    constexpr double Duration = Cycle - Dwell, RampTime = .23;
    double Travel = FMath::Max(0., Wrap(T - FirstStop, Cycle) - Dwell);
    if (Travel < RampTime)
        Travel = .5 * Travel * Travel / RampTime;
    else if (Travel > Duration - RampTime)
        Travel = Duration - RampTime - .5 * FMath::Square(Duration - Travel) / RampTime;
    else
        Travel -= RampTime * .5;
    return 420 * (floor((T - FirstStop) / Cycle) + Travel / (Duration - RampTime));
}
FVector Arc(FVector A, FVector B, double T, double Duration)
{
    return FMath::Lerp(A, B, T) + FVector(0, 0, 490 * Duration * Duration * T * (1 - T));
}
} // namespace
FVector FArrival::Ramp(double Angle)
{
    FRotator Rotation(-Angle, 0, 0);
    for (FName Name : {FName("DeckA"), FName("DeckB")})
        Part(Name)->SetActorRotation(Rotation);
    Move("DeckB", Pivot + Rotation.Vector() * 200);
    return Rotation.Vector();
}
void FArrival::Machine(double T)
{
    double PhaseTime = Wrap(T - FirstStop, Cycle);
    double Stroke = Smooth(PhaseTime, .29, .55) - Smooth(PhaseTime, .75, 1.26);
    Move("Ram", {PressX, BeltY, -184 - 233 * Stroke});
    bool Spark = PhaseTime > .51 && PhaseTime < .72;
    Hide("Flakes", !Spark);
    if (Spark)
        Part("Flakes")->SetActorScale3D(FVector(.78 + Smooth(PhaseTime, .51, .72) * .87));
    double Distance = Feed(T);
    for (int i = 0; i < 30; ++i)
        Move(Indexed(TEXT("Tread"), i), {3300 + Wrap(i * 60 + 30 + Distance, 1800), BeltY, BeltZ});
    for (int i = 0; i < 4; ++i)
    {
        double X = 3320 + Wrap(i * 420 + Distance, 1680);
        bool Formed = X > PressX + .01 || (FMath::Abs(X - PressX) < .01 && PhaseTime >= .55);
        FName Blank = Indexed(TEXT("Blank"), i), Drawn = Indexed(TEXT("Drawn"), i);
        Hide(Blank, Formed);
        Hide(Drawn, !Formed);
        Move(Formed ? Drawn : Blank, {X, BeltY, BeltZ + 2});
    }
}
void FArrival::StartFall(FVector Start, FRotator Rotation, bool Belt)
{
    Lock();
    Announcement = -1;
    Place(Pawn->GetActorLocation(), Rotation.Yaw);
    Origin = Start;
    InitialView = Rotation.GetNormalized();
    bActive = true;
    Part("BridgeFloor")->SetActorEnableCollision(false);
    if (Belt)
        Retry();
    else
        Sound("Shear", .72f);
}
void FArrival::Retry()
{
    Clock = Touchdown;
    bFailed = false;
    Evade = Window = -1;
    Ramp(40);
    Machine(Clock);
    Ride();
    Sound("Landing", .47f);
    Player->PlayerCameraManager->StartCameraFade(1, 0, .39f, FLinearColor::Black, false, false);
}
void FArrival::SetView(FVector Position, double Pitch, double Yaw, double Roll)
{
    Player->SetControlRotation({Pitch, Yaw, Roll});
    Pawn->SetActorLocation(Position - FVector(0, 0, 69), false, nullptr, ETeleportType::TeleportPhysics);
}
void FArrival::Falling(double Previous)
{
    double T = Clock;
    auto Cue = [&](double HitTime, FName Clip, float Pitch) {
        if (Previous < HitTime && T >= HitTime)
            Sound(Clip, .79f, Pitch);
    };
    Cue(1.24f, "Crack", .78f);
    Cue(1.72f, "Skid", .85f);
    Cue(3.48f, "Pipe", 1);
    Cue(4.37f, "Pipe", .68f);
    if (T < 2.85)
    {
        double Angle = 4 * Smooth(T, .23, .49) + 9 * Smooth(T, .62, .94) + 27 * Smooth(T, 1.22, 1.95);
        Angle += 2.5 * sin(15 * T) * Smooth(T, .7, 1.2) * (1 - Smooth(T, 1.65, 2.4));
        FVector Along = Ramp(Angle);
        double Grip = Smooth(T, 0, .92), Slide = FMath::Square(FMath::Max(0., (T - 1.42) / 1.43));
        double Distance = (Origin.X - Pivot.X) * (1 - Grip) + Grip * 132 + 268 * Slide;
        double Height = (Origin.Z - Pivot.Z) * (1 - Grip) + Grip * 107 - 29 * Smooth(T, 1.2, 2.35);
        double Side = (Origin.Y - BeltY) * (1 - Grip) + 8 * sin(T * 6) * Grip;
        SetView(Pivot + Along * Distance + FVector(0, Side, Height),
                InitialView.Pitch * (1 - Grip) - Angle - 17 * Grip,
                InitialView.Yaw * (1 - Grip) + 6 * sin(T * 4) * Grip, 6 * sin(T * 6) * Grip);
        return;
    }
    const FVector Lip(3346, -1940, 565), First(3510, -1952, 385), Second(3740, -1897, 74);
    const FVector Landing(4074 + Feed(Touchdown), BeltY, BeltZ + 73);
    if (T < 3.48)
    {
        double F = (T - 2.85) / .63;
        SetView(Arc(Lip, First, F, .63), -57 - 17 * F, -6 + 17 * F, -6 - 12 * F);
    }
    else if (T < 4.37)
    {
        double F = (T - 3.48) / .89;
        SetView(Arc(First, Second, F, .89), -74 + 49 * sin(UE_DOUBLE_PI * F), 11 - 27 * sin(UE_DOUBLE_PI * F),
                -18 + 36 * Smooth(F, 0, .66));
    }
    else
    {
        double F = (T - 4.37) / .99;
        SetView(Arc(Second, Landing, F, .99), -74 + 39 * sin(UE_DOUBLE_PI * F) + 23 * F, 11 - 15 * F,
                18 - 38 * Smooth(F, 0, .81));
    }
}
void FArrival::Ride()
{
    double Up = Smooth(Clock, Touchdown, Touchdown + .8);
    double Impact = 9 * sin((Clock - Touchdown) * 19) * (1 - Up);
    double Pitch = -51 + 58 * Up + 4 * sin(Clock * 3) + 8 * Smooth(Clock, 9.3, 10.6);
    SetView({4074 + Feed(Clock), BeltY, BeltZ + 73 - 19 * Up + Impact}, Pitch, -4 + 4 * Up,
            -20 + 17 * Up + Impact);
}
void FArrival::RollOff()
{
    double D = Clock - Evade, F = Smooth(D, 0, .86);
    double Start = 4074 + Feed(Evade), End = FMath::Min(4410., Start + 187);
    double X = Start + (End - Start) * Smooth(D, 0, 1.07);
    double Z = BeltZ + 54 + 38 * sin(F * UE_DOUBLE_PI) - 146 * Smooth(D, .35, .92) + 101 * Smooth(D, 1, 1.95);
    double Yaw = FMath::RadiansToDegrees(atan2(226., PressX - End));
    SetView({X, BeltY - 226 * F, Z}, 10 - 28 * sin(F * UE_DOUBLE_PI) - 12 * Smooth(D, .95, 1.8),
            Yaw * Smooth(D, .06, .91), -49 * sin(F * UE_DOUBLE_PI));
    if (Clock >= SecondStop + 1.36 && D >= 1.95)
    {
        bEscaped = true;
        Place({End, BeltY - 226, -482}, Yaw);
        Unlock();
    }
}
void FArrival::UpdateLine(double Dt)
{
    double Previous = Clock;
    Clock += Dt;
    Machine(Clock);
    if (Clock < Touchdown)
    {
        Falling(Previous);
        return;
    }
    if (Previous < Touchdown)
    {
        Sound("Landing", .62f);
        Player->PlayerCameraManager->StartCameraFade(.83f, 0, .43f, FLinearColor::Black, false, false);
    }
    auto CycleSound = [&](double Offset, FName Clip, float Volume) {
        if (floor((Clock - FirstStop - Offset) / Cycle) > floor((Previous - FirstStop - Offset) / Cycle))
            Sound(Clip, Volume);
    };
    CycleSound(.09f, "Hydraulics", .48f);
    CycleSound(.53f, "Stamp", .8f);
    CycleSound(Dwell, "Chain", .48f);
    if (bEscaped)
        return;
    if (bFailed)
    {
        if (Clock > SecondStop + 1.62)
            Retry();
        return;
    }
    // Accept the key while the previous rendered frame still showed the prompt.
    if (Window >= 0 && Hit(EKeys::SpaceBar))
    {
        Evade = Clock;
        Sound("Tumble", .72f);
    }
    Window = Evade < 0 && Clock >= WindowStart && Clock < WindowEnd
                 ? (WindowEnd - Clock) / (WindowEnd - WindowStart)
                 : -1;
    if (Evade >= 0)
        RollOff();
    else if (Clock >= SecondStop + .42)
    {
        bFailed = true;
        Player->PlayerCameraManager->StartCameraFade(0, 1, .07f, FLinearColor::Black, false, true);
    }
    else
        Ride();
}
