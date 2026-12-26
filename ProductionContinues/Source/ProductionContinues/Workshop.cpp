#include "Workshop.h"

using namespace Factory;

// Both the example map and untitled Walk previews carry the BuilderStart fixture.
static bool IsBuilderWalk(const FWorkshop &Game)
{
    return Game.Scenario != "Workshop" && !Game.bLineOnly && Game.Bindings().Contains("BuilderStart");
}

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
        {TEXT("Perception"), EKeys::Eight, TEXT("Noise radius"), "noise"},
        {TEXT("Perception"), EKeys::Nine, TEXT("Robot field of view"), "vision"},
        {TEXT("Player"), EKeys::Three, TEXT("Game speed"), "fast"},
        {TEXT("Player"), EKeys::One, TEXT("Go to workstation"), "desk"},
        {TEXT("Player"), EKeys::Two, TEXT("Go to lockers"), "locker"},
        {TEXT("Player"), EKeys::Six, TEXT("Go to hallway"), "hall"},
        {TEXT("Robot"), EKeys::Four, TEXT("Restart breach"), "restart"},
        {TEXT("Robot"), EKeys::P, TEXT("Peaceful"), "peaceful"},
        {TEXT("Robot"), EKeys::Five, TEXT("Jump scare and death"), "lethal"},
        {TEXT("Graphics"), EKeys::Seven, TEXT("Fisheye"), "fisheye"},
        {TEXT("Graphics"), EKeys::Zero, TEXT("Spotlight and volumetrics"), "lighting"},
    };
    if (Original && bHasRobot)
        Rows.Insert(FMenuRow{TEXT("Perception"), EKeys::J, TEXT("Equip throwable"), "bait"}, 2);
    if (!Original)
        Rows.RemoveAll([](const FMenuRow &Row) {
            return Row.Action == "desk" || Row.Action == "locker" || Row.Action == "hall";
        });
    if (!bHasRobot)
        Rows.RemoveAll([](const FMenuRow &Row) {
            return Row.Action == "restart" || Row.Action == "vision" || Row.Action == "peaceful" || Row.Action == "lethal";
        });
    const FMenuRow Starts[] = {
        {TEXT("Test hall"), EKeys::F3, TEXT("Go to entrance"), "StartArena"},
        {TEXT("Test hall"), EKeys::F4, TEXT("Go to throwing range"), "StartRange"},
        {TEXT("Test hall"), EKeys::F5, TEXT("Go to crawl course"), "StartCrawl"},
        {TEXT("Test hall"), EKeys::F6, TEXT("Go to obstacles"), "StartClimb"},
        {TEXT("Test hall"), EKeys::B, TEXT("Pull-up · 210 cm"), "StartHigh"},
        {TEXT("Test hall"), EKeys::G, TEXT("Sprint vault"), "StartVault"},
        {TEXT("Test hall"), EKeys::T, TEXT("Height limit · 225 cm"), "StartLimit"},
        {TEXT("Test hall"), EKeys::F7, TEXT("Test first aid"), "StartMedical"}};
    const bool Builder = IsBuilderWalk(*this);
    if (Builder)
    {
        Ladder.Setup(World);
        bBuilderGodMode = true;
        Rows.Insert(FMenuRow{TEXT("Builder"), EKeys::G, TEXT("God mode (infinite stamina)"), "builderGod"}, 0);
        Rows.Insert(FMenuRow{TEXT("Builder"), EKeys::R, TEXT("Return to start"), "builderReset"}, 1);
    }
    else
    {
        for (const auto &Start : Starts)
            if (Bindings().Contains(Start.Action)) Rows.Add(Start);
        if (Bindings().Contains("StartArena"))
        {
            Rows.Add({TEXT("Test hall"), EKeys::F8, TEXT("Reset test props"), "refill"});
            Rows.Add({TEXT("Test hall"), EKeys::F9, TEXT("Reaction test"), "quick"});
        }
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
    if (Original || Builder) Worker.Setup(*this);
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
    if (Command == "builderGod" && IsBuilderWalk(*this))
    {
        bBuilderGodMode = !bBuilderGodMode;
        if (bBuilderGodMode) RestoreVitals();
        return;
    }
    if (Command == "builderReset" && IsBuilderWalk(*this))
    {
        if (Hiding.bHidden) Hiding.Leave();
        Field.Reset();
        RestoreVitals();
        Worker.RefillSprint();
        bRestart=true;
        return;
    }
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
        Ladder.Stop(*this);
        if (Hiding.bHidden)
            Hiding.Leave();
        Place(SpawnLocation, SpawnView.Yaw);
        Player->SetControlRotation(SpawnView);
        bOpen = false;
        Pressed.Reset();
    }
    const bool Concealed = Hiding.bHidden || Hiding.Transition >= 0 || Ladder.Active();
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
    FString Hint;
    const bool Climbing = Ladder.Active();
    if (Climbing || (!bOpen && !Concealed && Target < 0 && !Field.Busy() && !Worker.Rig.Traverse.Active()))
    {
        Hint = Ladder.Update(*this, Dt);
        if (Climbing || Ladder.Active())
        {
            Prompt(Hint);
            return true;
        }
    }
    if (Hit(EKeys::E) && (Hiding.bHidden || Target >= 0) && !Movement->IsFalling() && !Hit(EKeys::SpaceBar) &&
        !Worker.Rig.Traverse.Active())
    {
        bOpen = false;
        if (!Hiding.bHidden && bHasRobot) Robot.WitnessEntry(Target);
        Hiding.Begin(Target);
    }
    if (Robot.bCaught && bLethal && !bBuilderGodMode && !bOpen && !Hiding.bHidden && Hiding.Transition < 0)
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
    if (!bOpen && Hiding.Transition < 0)
    {
        if (Hiding.bHidden || Target >= 0) Hint = TEXT("E");
        else if (Hint.IsEmpty() && !InFlightOrRecovering) Hint = Field.Update(Dt);
    }
    if (!bOpen && DrillTime >= 0)
        Drill.TickPractice(*this,DrillTime,Dt);
    Prompt(Hint, bOpen ? -1 : Drill.Remaining);
    return Blocked;
}
void FWorkshop::Play(double Dt)
{
#if !UE_BUILD_SHIPPING
    if (TestStep == 24 && IsBuilderWalk(*this)) CheckBuilderLadder();
#endif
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
