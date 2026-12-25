#include "Workshop.h"

using namespace Factory;
bool FWorkshop::Setup()
{
    const bool Original = Scenario == "Workshop";
    bHasStation = Original || bLineOnly || Bindings().Contains("Terminal");
    if (bHasStation && !Station.Setup(*this)) return false;
    if (bLineOnly)
        return true;
    bHasRobot = Original || Bindings().Contains("Bulkhead0");
    if (bHasRobot && (!Require({"Bulkhead0"}) || !Robot.Setup(*this, Hiding)))
        return false;
    SpawnLocation = Original ? FVector(-47,12,100) : Pawn->GetActorLocation();
    SpawnView = Original ? FRotator(-6,-99,0) : Player->GetControlRotation();
    Hiding.Setup(*this);
    Rows = {
        {TEXT("Wahrnehmung"), EKeys::Eight, TEXT("Geräuschradius"), "noise"},
        {TEXT("Wahrnehmung"), EKeys::Nine, TEXT("Sichtfeld des Roboters"), "vision"},
        {TEXT("Spieler"), EKeys::Three, TEXT("Spieltempo"), "fast"},
        {TEXT("Spieler"), EKeys::One, TEXT("Zum Arbeitsplatz"), "desk"},
        {TEXT("Spieler"), EKeys::Two, TEXT("Zu den Spinden"), "locker"},
        {TEXT("Spieler"), EKeys::Six, TEXT("Zum Flur"), "hall"},
        {TEXT("Roboter"), EKeys::Four, TEXT("Türsequenz neu starten"), "restart"},
        {TEXT("Roboter"), EKeys::P, TEXT("Friedlich"), "peaceful"},
        {TEXT("Roboter"), EKeys::Five, TEXT("Jumpscare und Tod"), "lethal"},
        {TEXT("Grafik"), EKeys::Seven, TEXT("Fisheye"), "fisheye"},
        {TEXT("Grafik"), EKeys::Zero, TEXT("Lichtkegel und Volumetrik"), "lighting"},
    };
    if (Original && bHasRobot)
        Rows.Insert(FMenuRow{TEXT("Wahrnehmung"), EKeys::J, TEXT("Wurfobjekt in die Hand"), "bait"}, 2);
    if (!Original)
        Rows.RemoveAll([](const FMenuRow &Row) {
            return Row.Action == "desk" || Row.Action == "locker" || Row.Action == "hall";
        });
    if (!bHasRobot)
        Rows.RemoveAll([](const FMenuRow &Row) {
            return Row.Action == "restart" || Row.Action == "vision" || Row.Action == "peaceful" || Row.Action == "lethal";
        });
    const FMenuRow Starts[] = {
        {TEXT("Testhalle"), EKeys::F3, TEXT("Zum Halleneingang"), "StartArena"},
        {TEXT("Testhalle"), EKeys::F4, TEXT("Zum Wurfstand"), "StartRange"},
        {TEXT("Testhalle"), EKeys::F5, TEXT("Zur Kriechstrecke"), "StartCrawl"},
        {TEXT("Testhalle"), EKeys::F6, TEXT("Zu den Hindernissen"), "StartClimb"},
        {TEXT("Testhalle"), EKeys::B, TEXT("Hochziehen · 210 cm"), "StartHigh"},
        {TEXT("Testhalle"), EKeys::G, TEXT("Geländer im Sprint"), "StartVault"},
        {TEXT("Testhalle"), EKeys::T, TEXT("Grenztest · 225 cm"), "StartLimit"},
        {TEXT("Testhalle"), EKeys::F7, TEXT("Erste Hilfe testen"), "StartMedical"}};
    for (const auto &Start : Starts)
        if (Bindings().Contains(Start.Action)) Rows.Add(Start);
    if (Bindings().Contains("StartArena"))
    {
        Rows.Add({TEXT("Testhalle"), EKeys::F8, TEXT("Testobjekte zurücksetzen"), "refill"});
        Rows.Add({TEXT("Testhalle"), EKeys::F9, TEXT("Reaktionstest"), "quick"});
    }
    Field.OnImpact = [this](FVector Point, AActor *HitActor) {
        if (bHasRobot) Robot.HearImpact(Point);
        if (HitActor)
            for (const auto &Pair : Bindings())
            {
                FString Suffix = Pair.Key.ToString();
                if (Pair.Value != HitActor || !Suffix.RemoveFromStart(TEXT("Target"))) continue;
                FName Lamp(*(TEXT("Signal") + Suffix));
                if (!Bindings().Contains(Lamp)) continue;
                Show(Lamp, Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Status")));
                Scored.Add(Lamp);
                Sound("Relay");
                break;
            }
        return false;
    };
    LoadSounds(TEXT("Arrival"), {"Relay"});
    LoadSounds(TEXT("Hall"), {"Fault"});
    if (Original) Worker.Setup(*this);
    if (!bHasRobot) return true;
    for (FName Name : TArray<FName>{"FatalFace", "FatalEnd"})
        Frames.Add(Name, Asset<UMaterialInterface>(TEXT("/Game/Hall/M_") + Name.ToString()));
    return true;
}
void FWorkshop::ResetRange()
{
    Field.Reset(true);
    for (auto Key : Scored)
        Show(Key, Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Stop")));
    Scored.Reset();
}
void FWorkshop::Action(FName Command)
{
    if (Worker.Action(Command)) return;
    if (bHasRobot && (Command == "desk" || Command == "locker" || Command == "hall" ||
                      Command.ToString().StartsWith(TEXT("Start"))))
        Robot.CancelSearch();
    if (Command == "bait")
    {
        if (!Hiding.bHidden && !Field.Busy())
        {
            for (int i = 0; i < Field.Throwables.Num(); ++i)
                if (!Part(Field.Throwables[i].Name)->IsHidden())
                {
                    Field.PickUp(i);
                    bOpen = false;
                    break;
                }
        }
        return;
    }
    if (Command == "refill")
    {
        ResetRange();
        return;
    }
    if (Command == "quick")
    {
        DrillTime = 0;
        Drill = {};
        bOpen = false;
        return;
    }
    if (Command.ToString().StartsWith(TEXT("Start")) && Bindings().Contains(Command))
    {
        if (Hiding.bHidden) Hiding.Leave();
        ResetRange();
        auto *Start = Part(Command);
        Place(Start->GetActorLocation(), Start->GetActorRotation().Yaw);
        if (Command == "StartMedical") Health = 12;
        if (Command == "StartRange" || Command == "StartMedical")
            Player->SetControlRotation({-31, Start->GetActorRotation().Yaw, 0});
        bOpen = false;
        return;
    }
    if (Command == "restart")
    {
        Field.Reset();
        bRestart = true;
        return;
    }
    if (Command != "desk" && Command != "hall" && Command != "locker")
        return;
    Field.Reset();
    if (Hiding.bHidden)
        Hiding.Leave();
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
        RestoreVitals();
        Worker.RefillSprint();
        ResetRange();
        bRestart = true;
    }
    if (bRestart)
    {
        if (Hiding.bHidden)
            Hiding.Leave();
        Place(SpawnLocation, SpawnView.Yaw);
        Player->SetControlRotation(SpawnView);
        bOpen = false;
        Pressed.Reset();
    }
    const bool Concealed = Hiding.bHidden || Hiding.Transition >= 0;
    if (Worker.Enabled() && Movement->IsFalling()) Pressed.Remove(EKeys::C);
    Locomotion(Dt, Concealed || Worker.Rig.Traverse.Active());
    Worker.Update(Dt, Concealed, DrillTime >= 0);
    if (bHasRobot)
        Robot.Update(Dt, bRestart || Hit(EKeys::F2), Hiding.bHidden || Hiding.Transition >= 0);
    bRestart = false;
    // A thrown item keeps flying while the player slips into a locker.
    const bool InFlightOrRecovering = Field.Busy() && !Field.bHeld;
    if (InFlightOrRecovering) Field.Update(Dt);
    if (Hiding.Transition >= 0)
    {
        const bool Dragging = Hiding.bDragged;
        Hiding.Animate(Dt);
        if (!Dragging || Hiding.Transition >= 0) return true;
        Robot.bCaught = true;
        Pressed.Remove(EKeys::E);
    }
    int Target = Field.bHeld ? -1 : Hiding.TargetLocker();
    if (Hit(EKeys::E) && (Hiding.bHidden || Target >= 0) && !Movement->IsFalling() && !Hit(EKeys::SpaceBar) &&
        !Worker.Rig.Traverse.Active())
    {
        bOpen = false;
        if (!Hiding.bHidden && bHasRobot) Robot.WitnessEntry(Target);
        Hiding.Begin(Target);
    }
    if (Robot.bCaught && bLethal && !bOpen && !Hiding.bHidden && Hiding.Transition < 0)
    {
        Death = 0;
        Worker.Rig.Traverse.Stop(*this,true);
        Player->SetIgnoreMoveInput(true);
        Player->SetIgnoreLookInput(true);
        Movement->StopMovementImmediately();
        Prompt({});
        Sound("Fault", .78f);
        DeathScreen(Dt);
        return true;
    }
    if (Worker.Rig.Traverse.Active()) { Prompt({}); return true; }
    bool Blocked = bOpen || Hiding.bHidden || Hiding.Transition >= 0;
    FString Hint;
    if (!bOpen && Hiding.Transition < 0)
    {
        if (Hiding.bHidden || Target >= 0) Hint = TEXT("E");
        else if (!InFlightOrRecovering) Hint = Field.Update(Dt);
    }
    if (!bOpen && DrillTime >= 0)
    {
        DrillTime += Dt;
        if (Drill.Update(DrillTime, .65, 2.62, Hit(EKeys::SpaceBar)))
        {
            Sound("Relay");
            DrillTime = -1;
        }
        else if (DrillTime >= 2.62)
        {
            Sound("Fault", .35f);
            DrillTime = -1;
        }
    }
    Prompt(Hint, bOpen ? -1 : Drill.Remaining);
    return Blocked;
}
void FWorkshop::Play(double Dt)
{
    // The test camera must not move the player's hearing, line of sight or throw origin.
    if (Worker.Rig.Third)
    {
        Eye = Camera->GetComponentLocation();
        View = Player->GetControlRotation();
        Forward = View.Vector();
    }
    bool Blocked = !bLineOnly && Workshop(Dt);
    Worker.Animate(Dt, Hiding.bHidden || Hiding.Transition >= 0 || HasDied());
    Hide("Aim", Blocked || Worker.Rig.Third);
    if (bHasStation) Station.Update(Dt, Blocked || Field.Busy());
}
