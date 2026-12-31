#include "Workshop.h"
#include "FactoryTerminal.h"
#include "EngineUtils.h"

using namespace Factory;
FWorkshop::~FWorkshop()
{
    Sense.Shutdown();
    RestoreWing();
    Systems.HideHelp();
    Systems.Remote.Disconnect(true);
    if (!Systems.Ready() || !IsValid(World) || World->bIsTearingDown) return;
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag("WorkshopSystemFixture")) It->Destroy();
}

bool FWorkshop::Setup()
{
    const bool Original = Scenario == "Workshop";
    bHasStation = Original || bLineOnly || Bindings().Contains("Terminal");
    if (bHasStation && !Station.Setup(*this)) return false;
    if (bLineOnly)
    {
        LoadSounds(TEXT("Arrival"), {"Relay"});
        LoadSounds(TEXT("Hall"), {"Fault"});
        Stations.Start(*this,nullptr);
        return true;
    }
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
    for (const auto &Start : Starts)
        if (Bindings().Contains(Start.Action)) Rows.Add(Start);
    if (Bindings().Contains("StartArena"))
    {
        Rows.Add({TEXT("Test hall"), EKeys::F8, TEXT("Reset test props"), "refill"});
        Rows.Add({TEXT("Test hall"), EKeys::F9, TEXT("Reaction test"), "quick"});
    }
    Field.OnImpact = [this](FVector Point, AActor *HitActor) {
        if (bHasRobot) Robot.HearImpact(Point);
        if (Stations.Impact(HitActor)) { Sound("Fault",.51f); return true; }
        if (Systems.Ready() && (Systems.Watch.Impact(HitActor) || Systems.DockWatch.Impact(HitActor)))
        {
            Sound("Fault", .51f);
            return true;
        }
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
    Stations.Start(*this,bHasRobot?&Robot:nullptr);
    for (TActorIterator<AFactoryTerminal> It(World); It; ++It)
    {
        Terminals.Add(*It);
        RegisterDisplay(It->Screen);
        if (Original && It->Circuit=="Inspection") LineDesk=*It;
    }
    if (LineDesk.IsValid())
    {
        Rows.Add({TEXT("Test hall"), EKeys::Q, TEXT("Go to line terminal"), "lineDesk"});
        Rows.Add({TEXT("Test hall"), EKeys::X, TEXT("Reset terminal and line"), "resetDesk"});
    }
    if (Original)
    {
        Lamp.Setup(*this);
        Systems.Setup(*this,Robot);
        BuildServiceWing();
        Flood.Setup(*this);
        Swim.Setup(*this,Worker);
        Sense.Setup(*this);
        if (!Access.Setup(*this)) return false;
        Robot.Passage=&Access;
        Duct.Setup(*this);
        Memory.Setup(*this);
        BindFixture("LabSupply",Systems.Supply);
        Rows.Add({TEXT("Systems"), EKeys::Insert, TEXT("Surveillance camera"), "labCamera"});
        Rows.Add({TEXT("Systems"), EKeys::Delete, TEXT("Oscilloscope"), "labSignal"});
        Rows.Add({TEXT("Systems"), EKeys::C, TEXT("Power cabinet (signal ready)"), "labPatch"});
        Rows.Add({TEXT("Systems"), EKeys::Home, TEXT("Robot control"), "labRemote"});
        Rows.Add({TEXT("Systems"), EKeys::BackSpace, TEXT("Reset all stations"), "labReset"});
        Rows.Add({TEXT("Service wing"), EKeys::Tab, TEXT("Flooded pump works"), "serviceFlood"});
        Rows.Add({TEXT("Service wing"), EKeys::D, TEXT("Security door"), "serviceDoor"});
        Rows.Add({TEXT("Service wing"), EKeys::F10, TEXT("Steel cabinet barricade"), "serviceCabinet"});
        Rows.Add({TEXT("Service wing"), EKeys::A, TEXT("Barricade and breach drill"), "serviceAttack"});
        Rows.Add({TEXT("Service wing"), EKeys::S, TEXT("Memory recovery"), "serviceCard"});
        Rows.Add({TEXT("Service wing"), EKeys::W, TEXT("Ventilation tools"), "serviceVent"});
    }
    if (Original || Bindings().Contains("BuilderStart")) Worker.Setup(*this);
    if (Bindings().Contains("BuilderStart"))
        Rows.Add({TEXT("Blockout"), EKeys::R, TEXT("Return to start"), "builderReset"});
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
    if (Swim.Active() && (Command.ToString().StartsWith(TEXT("service")) || Command.ToString().StartsWith(TEXT("Start")) ||
        Command.ToString().StartsWith(TEXT("lab")) || Command=="lineDesk" || Command=="desk" ||
        Command=="hall" || Command=="locker" || Command=="restart"))
    {
        Swim.Reset();
        Sense.Reset(); Flood.Reset();
        Blackout=0.;
    }
    if (Systems.Ready() && (Command.ToString().StartsWith(TEXT("lab")) || Command.ToString().StartsWith(TEXT("service"))))
    {
        if (Hiding.bHidden) Hiding.Leave();
        if (Worker.Rig.Third) Worker.Action("orbit");
        Robot.CancelSearch();
        Field.Reset();
        DrillTime=-1;
        Drill={};
        if (Robot.Drilling()) Robot.EndDoorDrill();
        if (Command=="labReset") { Systems.Reset(); Stations.Reset(); ResetAccess(); }
        if (Command.ToString().StartsWith(TEXT("service")))
        {
            Systems.Remote.Disconnect();
            bOpen=false;
            if (Command=="serviceFlood")
            {
                Swim.Reset();
                Sense.Reset(); Flood.Reset();
                Blackout=0.;
                Lamp.Reset();
                Place({-3580,3555,100},180);
                Player->SetControlRotation({-13,180,0});
            }
            else if (Command=="serviceVent") Duct.Jump();
            else if (Command=="serviceCard") Memory.Jump();
            else
            {
                const bool Attack=Command=="serviceAttack";
                const bool Tall=Command=="serviceCabinet";
                Access.Jump(Attack || Tall,Tall);
                if (Attack) Robot.BeginDoorDrill();
            }
            return;
        }
        const int Index=Command=="labCamera" || Command=="labReset"?0:Command=="labSignal"?1:Command=="labPatch"?2:3;
        Systems.Jump(Index,true);
        return;
    }
    if (Worker.Action(Command)) return;
    if (Command=="resetDesk")
    {
        ResetTerminals();
        bOpen=false;
        return;
    }
    if (Command=="lineDesk" && LineDesk.IsValid())
    {
        if (Hiding.bHidden) Hiding.Leave();
        if (bHasRobot) Robot.CancelSearch();
        Field.Reset();
        const FTransform T=LineDesk->GetActorTransform();
        Place(T.TransformPositionNoScale({-90,0,-45}),T.Rotator().Yaw);
        Player->SetControlRotation({-11,T.Rotator().Yaw,0});
        bOpen=false;
        return;
    }
    if (Command=="builderReset" && Bindings().Contains("BuilderStart"))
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
        Stations.Reset();
        Systems.Reset();
        ResetAccess();
        ResetTerminals();
        if (Hiding.bHidden)
            Hiding.Leave();
        Place(SpawnLocation, SpawnView.Yaw);
        Player->SetControlRotation(SpawnView);
        bOpen = false;
        Pressed.Reset();
    }
    const bool Concealed = Hiding.bHidden || Hiding.Transition >= 0;
    if (Worker.Enabled() && Movement->IsFalling()) Pressed.Remove(EKeys::C);
    const bool Linked=Systems.Remote.Active() || Stations.Driving();
    AccessCaption.Reset();
    AtFixture=false;
    if (Systems.Ready())
    {
        const bool Available=!Swim.Active() && !Linked && !Concealed && !bOpen && !bMenuInput && !Worker.Rig.Third &&
            !Field.Busy() && !Worker.Rig.Traverse.Active() && DrillTime<0;
        AccessCaption=Access.Tick(Dt,Available && !Duct.Busy() && !Memory.Busy());
        const FString Tool=Duct.Tick(Dt,Available && !Access.Busy() && !Memory.Busy());
        if (!Tool.IsEmpty()) AccessCaption=Tool;
        AtFixture=Access.Busy() || Memory.Busy() || Duct.Busy();
    }
    if (Systems.Ready() && Swim.Tick(Dt,!Linked && !Concealed && !bOpen && !AtFixture &&
                                     !Worker.Rig.Traverse.Active() && !bMenuInput))
    {
        if (Swim.Drowned())
        {
            Blackout+=Dt;
            if (Blackout>=1. && Hit(EKeys::R)) Action("serviceFlood");
        }
        else Worker.Update(Dt,true,false);
        if (bHasRobot)
        {
            TGuardValue<float> Muffle(Robot.ListenerGain,Swim.Under()?.065f:.32f);
            Robot.Update(Dt,false,true);
        }
        if (Field.bHeld) Field.ReturnHeldItem();
        else if (Field.Busy()) Field.Update(Dt);
        Prompt({});
        return true;
    }
    Locomotion(Dt,Linked || Concealed || Worker.Rig.Traverse.Active() || Access.Busy() || Memory.Busy());
    if (!Linked) Worker.Update(Dt,Concealed || AtFixture,DrillTime>=0);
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
        Robot.bCaught = !bPeaceful;
        Pressed.Remove(EKeys::E);
    }
    int Target = Field.bHeld ? -1 : Hiding.TargetLocker();
    if (!Linked && Hit(EKeys::E) && (Hiding.bHidden || Target >= 0) && !Movement->IsFalling() && !Hit(EKeys::SpaceBar) &&
        !Worker.Rig.Traverse.Active())
    {
        bOpen = false;
        if (!Hiding.bHidden && bHasRobot) Robot.WitnessEntry(Target);
        Hiding.Begin(Target);
    }
    if (!bPeaceful && Robot.bCaught && bLethal && !bOpen && !Hiding.bHidden && Hiding.Transition < 0)
    {
        Stations.Reset();
        Systems.Reset();
        ResetAccess();
        ResetTerminals();
        Death = 0;
        Worker.Rig.Traverse.Stop(*this,true);
        Player->SetIgnoreMoveInput(true);
        Player->SetIgnoreLookInput(true);
        Movement->StopMovementImmediately();
        Prompt({});
        // No alarm sting on capture.
        DeathScreen(Dt);
        return true;
    }
    if (Linked)
    {
        if (Systems.Remote.Active()) Systems.Remote.Drive(Dt,Robot.bVisible || Systems.Watch.Alarm() || Systems.DockWatch.Alarm());
        return true;
    }
    if (AtFixture || Worker.Rig.Traverse.Active()) { Prompt({}); return true; }
    bool Blocked = bOpen || Hiding.bHidden || Hiding.Transition >= 0;
    FString Hint;
    if (!bOpen && Hiding.Transition < 0)
    {
        if (Hiding.bHidden || Target >= 0) Hint = TEXT("E");
        else if (!InFlightOrRecovering) Hint = Field.Update(Dt);
    }
    if (!bOpen && DrillTime >= 0)
        Drill.TickPractice(*this,DrillTime,Dt);
    Prompt(Hint, bOpen ? -1 : Drill.Remaining);
    return Blocked;
}
void FWorkshop::Play(double Dt)
{
    // The test camera must not move the player's hearing, line of sight or throw origin.
    if (Worker.Rig.Third || Systems.Remote.Active() || Stations.Driving() || Access.Peeking())
    {
        Eye = Camera->GetComponentLocation();
        View = Player->GetControlRotation();
        Forward = View.Vector();
    }
    bool Blocked = !bLineOnly && Workshop(Dt);
    if (Duct.Busy()) Duct.Animate(Worker,Dt);
    else Worker.Animate(Dt,Hiding.bHidden || Hiding.Transition>=0 || HasDied());
    const bool CanUse=!Blocked && !Field.Busy() && !Worker.Rig.Third && !bMenuInput && DrillTime<0;
    if (Systems.Ready())
    {
        const FString Note=Memory.Tick(Dt,CanUse || Memory.Busy());
        if (!Note.IsEmpty()) AccessCaption=Note;
        Access.PoseHands();
        if (Swim.Climbing())
            AccessCaption=Worker.Rig.Traverse.Hanging()?TEXT("Tap Space  Pull up     C  Let go"):TEXT("");
        else if (Swim.Active() && !HasDied())
        {
            const double X=Pawn->GetActorLocation().X;
            const bool AtBank=FFloodHall::StartX-X<95. || X-FFloodHall::EndX<95.;
            if (Swim.Under()) AccessCaption=TEXT("Space  Rise     RMB  Echo     Shift  Fast");
            else if (AtBank) AccessCaption=TEXT("Face edge     Space  Grab     C  Dive");
            else AccessCaption=TEXT("C  Dive     Shift  Fast     L  Flashlight");
        }
        else if (Pawn->GetActorLocation().X<-3350 && Pawn->GetActorLocation().X>-3750)
            AccessCaption=TEXT("C  Dive     Space  Rise     L  Flashlight");
        AccessHint((HasDied() || bOpen) ? FString() : AccessCaption);
    }
    Systems.Tick(Dt,CanUse && Movement->IsMovingOnGround(),Hiding.bHidden || HasDied(),&Robot);
    Stations.Update(Dt,CanUse && !Systems.Remote.Active() && Movement->IsMovingOnGround(),Hiding.bHidden || HasDied());
    const bool Sight=!Blocked && !Memory.Busy() && !Worker.Rig.Third && !Systems.Remote.Active() && !Stations.Driving();
    if (Systems.Ready())
    {
        Lamp.Tick(Dt);
        SwimPose.Animate(*this,Dt,Swim.Active() && !Swim.Climbing() && !Swim.Drowned(),Swim.Under(),Swim.Speed(),Swim.Fast());
        Sense.Tick(Dt,Swim,(Sight || Swim.Active()) && !Swim.Climbing() && !HasDied() && !bOpen,
                   Blackout,Swim.Under() && Worker.Value("torch")==TEXT("On"));
        Flood.Tick(Time,Swim.Under(),Sense.Impact);
    }
    Hide("Aim", Systems.Ready() || !Sight);
    UpdateTerminals(Dt,CanUse && !Systems.Remote.Active() && !Stations.Driving());
    if (bHasStation) Station.Update(Dt, Blocked || Field.Busy());
}

void FWorkshop::ResetTerminals()
{
    if (LineDesk.IsValid()) Station.Reset();
    bReadMessage=false;
    for (auto& T:Terminals)
        if (T.IsValid()) T->ResetSession();
}

void FWorkshop::UpdateTerminals(double Dt, bool bCanUse)
{
    for (auto& Ref:Terminals)
    {
        auto* Desk=Ref.Get();
        if (!Desk) continue;
        const bool Line=bHasStation && Desk->Circuit=="Inspection";
        if (Line)
        {
            if (Desk->CurrentPage()=="Message") bReadMessage=true;
            Desk->SetField("unread",bReadMessage?TEXT(""):TEXT("    /    1 NEW"));
            Desk->SetField("state",Station.bHold?TEXT("HOLD"):Station.bTestRun?TEXT("TEST"):TEXT("AUTO"));
            Desk->SetField("motion",Station.bHold?TEXT("RESUME LINE"):TEXT("HOLD LINE"));
            Desk->SetField("cycle",Station.bTestRun?TEXT("END TEST RUN"):TEXT("START TEST RUN"));
            Desk->SetField("phase",Station.bHold?TEXT("Line held at this position."):
                Station.Phase=="Travel"?TEXT("Carrier moving."):
                Station.Phase=="Scan"?TEXT("Scan in progress."):
                Station.bTestRun?TEXT("Passing sample ungraded."):
                Station.Phase=="Wait"?TEXT("Awaiting inspection verdict."):TEXT("Verdict recorded."));
        }
        const FName Action=Desk->Drive(Eye,Forward,Pawn,bCanUse,Hit(EKeys::LeftMouseButton),Dt);
        if (Desk->ConsumedClick()) Pressed.Remove(EKeys::LeftMouseButton);
        if (!Line || Action.IsNone()) continue;
        if (Action=="Hold") Station.bHold=!Station.bHold;
        else if (Action=="TestRun") Station.ToggleTestRun();
        else continue;
        Sound("Relay",.44f);
    }
}
