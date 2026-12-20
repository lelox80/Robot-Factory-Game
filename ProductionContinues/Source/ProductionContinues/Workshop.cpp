#include "Workshop.h"

using namespace Factory;
namespace
{
const FVector Lockers[] = {{-647, -315, 0}, {-647, -210, 0}, {-647, -105, 0},  {-647, 0, 0},     {-647, 105, 0},
                           {-647, 210, 0},  {-647, 315, 0},  {-350, 343, -90}, {-256, 343, -90}, {-162, 343, -90}};
const FName Findings[] = {"Full", "Blind", "Full", "Cut"};
} // namespace
bool FWorkshop::Setup()
{
    if (!Require({"Terminal", "Xray", "Beam"}) || !RequireSeries(TEXT("Head"), 9))
        return false;
    for (FName Name : TArray<FName>{"Wait", "Accept", "Reject", "Travel", "Scan", "Good", "Bad", "Blank", "Full",
                                    "Blind", "Cut"})
        Frames.Add(Name, Asset<UMaterialInterface>(TEXT("/Game/Line/M_") + Name.ToString()));
    Show("Xray", Frames["Blank"]);
    Show("Terminal", Frames["Travel"]);
    Hide("Beam", true);
    if (bLineOnly)
        return true;
    if (!RequireSeries(TEXT("Door"), 10) || !Require({"Bulkhead0"}) || !Robot.Setup(*this))
        return false;
    Rows = {
        {TEXT("Wahrnehmung"), EKeys::Eight, TEXT("Geräuschradius"), "noise"},
        {TEXT("Wahrnehmung"), EKeys::Nine, TEXT("Sichtfeld des Roboters"), "vision"},
        {TEXT("Spieler"), EKeys::Three, TEXT("Spieltempo"), "fast"},
        {TEXT("Spieler"), EKeys::One, TEXT("Zum Arbeitsplatz"), "desk"},
        {TEXT("Spieler"), EKeys::Two, TEXT("Zu den Spinden"), "locker"},
        {TEXT("Spieler"), EKeys::Six, TEXT("Zum Flur"), "hall"},
        {TEXT("Roboter"), EKeys::Four, TEXT("Türsequenz neu starten"), "restart"},
        {TEXT("Roboter"), EKeys::Five, TEXT("Jumpscare und Tod"), "lethal"},
        {TEXT("Grafik"), EKeys::Seven, TEXT("Fisheye"), "fisheye"},
        {TEXT("Grafik"), EKeys::Zero, TEXT("Lichtkegel und Volumetrik"), "lighting"},
    };
    LoadSounds(TEXT("Hall"), {"Fault"});
    for (FName Name : TArray<FName>{"Hide", "Exit", "FatalFace", "FatalEnd"})
        Frames.Add(Name, Asset<UMaterialInterface>(TEXT("/Game/Hall/M_") + Name.ToString()));
    return true;
}
void FWorkshop::Station(double Dt, bool Blocked)
{
    Hide("Aim", Blocked);
    auto Change = [this](FName Next) {
        Phase = Next;
        Elapsed = 0;
        Show("Terminal", Frames[Next]);
        Hide("Beam", Next != "Scan");
    };
    Elapsed += Dt;
    if (Phase == "Travel")
    {
        double Progress = FMath::Min(1., Elapsed / 2.1);
        for (int i = 0; i < 9; ++i)
        {
            double Y = Wrap((i + Count - 1 + Progress) * 114 - 96 + 513, 1026) - 513;
            Move(Indexed(TEXT("Head"), i), {200, Y, 96});
        }
        if (Progress >= 1)
            Change("Scan");
    }
    else if (Phase == "Scan")
    {
        double Progress = FMath::Min(1., Elapsed / 1.6);
        Move("Beam", {127, -96, 160 - 50 * Progress});
        if (Progress >= 1)
        {
            Show("Xray", Frames[Finding]);
            Change("Wait");
        }
    }
    else if (Phase == "Wait")
    {
        FName Hover = "Wait";
        if (!Blocked && Forward.X > 0 && Eye.X < 91 && (91 - Eye.X) / Forward.X <= 180)
        {
            FVector Point = Eye + Forward * ((91 - Eye.X) / Forward.X);
            double X = (Point.Y - 28) * 8 + 256, Y = (145 - Point.Z) * 8 + 200;
            if (X >= 28 && X <= 484)
            {
                if (FMath::Abs(Y - 207) <= 45)
                    Hover = "Accept";
                if (FMath::Abs(Y - 319) <= 45)
                    Hover = "Reject";
            }
        }
        Show("Terminal", Frames[Hover]);
        if (Hover != "Wait" && Hit(EKeys::LeftMouseButton))
            Change((Hover == "Accept") == (Finding == "Full") ? "Good" : "Bad");
    }
    else if (Elapsed >= 1.5)
    {
        ++Count;
        Finding = Findings[Count < 4 ? Count : FMath::RandRange(0, 3)];
        Show("Xray", Frames["Blank"]);
        Change("Travel");
    }
}
int FWorkshop::TargetLocker() const
{
    for (int i = 0; i < 10; ++i)
    {
        FVector L = Lockers[i];
        bool Side = L.Z != 0;
        double Component = Side ? Forward.Y : -Forward.X;
        if (Component < .35)
            continue;
        double Distance = (Side ? L.Y - 42 - Eye.Y : Eye.X - L.X - 42) / Component;
        if (Distance <= 0 || Distance >= 165)
            continue;
        FVector Point = Eye + Forward * Distance;
        if (FMath::Abs(Side ? Point.X - L.X : Point.Y - L.Y) < 44 && Point.Z > 0 && Point.Z < 220)
            return i;
    }
    return -1;
}
void FWorkshop::Begin(int Index)
{
    if (!bHidden)
    {
        Locker = Index;
        ReturnLocation = Pawn->GetActorLocation();
        ReturnView = Player->GetControlRotation();
        Seat = FVector(Lockers[Index].X, Lockers[Index].Y, 166 - Eye.Z + ReturnLocation.Z);
        Player->SetIgnoreMoveInput(true);
        Movement->StopMovementImmediately();
        Movement->DisableMovement();
        Pawn->SetActorEnableCollision(false);
    }
    Player->SetIgnoreLookInput(true);
    StartView = Player->GetControlRotation();
    Transition = 0;
}
void FWorkshop::Leave()
{
    Pawn->SetActorLocation(ReturnLocation, false, nullptr, ETeleportType::TeleportPhysics);
    Player->SetControlRotation(ReturnView);
    Pawn->SetActorEnableCollision(true);
    Movement->SetMovementMode(MOVE_Walking);
    Player->SetIgnoreMoveInput(false);
    bHidden = false;
}
void FWorkshop::Animate(double Dt)
{
    Transition = FMath::Min(1., Transition + Dt / 1.26);
    double Path = bHidden ? 1 - Transition : Transition;
    double Opening = Smooth(Path, .08, .36) - Smooth(Path, .72, 1);
    FVector L = Lockers[Locker];
    Part(Indexed(TEXT("Door"), Locker))->SetActorRotation(FRotator(0, L.Z + 96 * Opening, 0));
    FVector Approach = FVector(L.X, L.Y, ReturnLocation.Z) + FRotator(0, L.Z, 0).Vector() * 126;
    FVector Pos =
        FMath::Lerp(ReturnLocation, Approach, Smooth(Path, 0, .32)) + (Seat - Approach) * Smooth(Path, .32, .79);
    double Dip = sin(UE_DOUBLE_PI * Smooth(Path, .25, .85));
    Pos.Z -= 10 * Dip;
    Pawn->SetActorLocation(Pos, false, nullptr, ETeleportType::TeleportPhysics);
    FRotator End = bHidden ? ReturnView : FRotator(0, L.Z, 0);
    double Turn = bHidden ? Smooth(Transition, .31, .94) : Smooth(Transition, .42, .87);
    double Delta = Wrap(End.Yaw - StartView.Yaw + 180, 360) - 180;
    if (FMath::Abs(Delta) > 90)
        Delta -= copysign(360., Delta);
    double Pitch = StartView.Pitch + (Wrap(End.Pitch - StartView.Pitch + 180, 360) - 180) * Turn;
    Player->SetControlRotation({Pitch - 6 * Dip, StartView.Yaw + Delta * Turn, 0});
    if (Transition >= 1)
    {
        Transition = -1;
        Player->SetIgnoreLookInput(false);
        if (bHidden)
            Leave();
        else
            bHidden = true;
    }
}
void FWorkshop::Action(FName Command)
{
    if (Command == "restart")
    {
        bRestart = true;
        return;
    }
    if (Command != "desk" && Command != "hall" && Command != "locker")
        return;
    if (bHidden)
        Leave();
    if (Command == "desk")
        Place({-47, 12, 100}, 3);
    else if (Command == "hall")
    {
        Place({-500, 160, 100}, 90);
        bOpen = false;
    }
    else
        Place({-478, 0, 100}, 180);
}
void FWorkshop::DeathScreen(double Dt)
{
    Death += Dt;
    bool Face = Death < .74;
    double Size = Face ? .398 + .092 * Smooth(Death, 0, .24) : .54;
    double Shake = .3 * sin(48 * Death);
    Part("Menu")->SetActorRelativeLocation(Face ? FVector(12, Shake, -8 * Size + Shake * .6) : FVector(12, 0, 0));
    Part("Menu")->SetActorScale3D({1, Size, Size});
    Show("Menu", Frames[Face ? "FatalFace" : "FatalEnd"]);
}
bool FWorkshop::Workshop(double Dt)
{
    if (Death >= 0)
    {
        if (Death < .74 || !Hit(EKeys::R))
        {
            DeathScreen(Dt);
            return true;
        }
        Player->SetIgnoreMoveInput(false);
        Player->SetIgnoreLookInput(false);
        Hide("Menu", true);
        Death = -1;
        bRestart = true;
    }
    if (bRestart)
    {
        if (bHidden)
            Leave();
        Place({-47, 12, 100}, -99);
        Player->SetControlRotation({-6, -99, 0});
        bOpen = false;
        Pressed.Reset();
    }
    Locomotion(Dt, bHidden || Transition >= 0);
    Robot.Update(Dt, bRestart || Hit(EKeys::F2), bHidden || Transition >= 0);
    bRestart = false;
    if (Transition >= 0)
    {
        Animate(Dt);
        return true;
    }
    int Target = TargetLocker();
    if (Hit(EKeys::E) && (bHidden || Target >= 0))
    {
        bOpen = false;
        Begin(Target);
    }
    if (Robot.bCaught && bLethal && !bOpen && !bHidden && Transition < 0)
    {
        Death = 0;
        Player->SetIgnoreMoveInput(true);
        Player->SetIgnoreLookInput(true);
        Movement->StopMovementImmediately();
        Hide("Hint", true);
        Sound("Fault", .78f);
        DeathScreen(Dt);
        return true;
    }
    bool Hint = Transition < 0 && !bOpen && (bHidden || Target >= 0);
    Show("Hint", Hint ? Frames[bHidden ? "Exit" : "Hide"] : nullptr);
    return bOpen || bHidden || Transition >= 0;
}
void FWorkshop::Play(double Dt)
{
    Station(Dt, !bLineOnly && Workshop(Dt));
}
