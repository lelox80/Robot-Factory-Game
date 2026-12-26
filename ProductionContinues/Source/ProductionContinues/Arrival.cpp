#include "Arrival.h"
#include "Components/AudioComponent.h"
#include "Components/SpotLightComponent.h"

using namespace Factory;

bool FArrival::Setup()
{
    if (!Require({"Watch", "Cover",     "Power",   "Ring",       "Breaker",     "Door",        "DoorBlock",
                  "Gate",  "GateBlock", "Linen",   "LinenBlock", "Crates",      "CratesBlock", "Camera",
                  "Guard",     "Release", "Ladder",     "LadderBlock", "Latch",       "BridgeFloor",
                  "DeckA", "DeckB",     "Ram",     "Flakes"}) ||
        !RequireSeries(TEXT("Tread"), 30) || !RequireSeries(TEXT("Blank"), 4) ||
        !RequireSeries(TEXT("Drawn"), 4) || !RequireSeries(TEXT("Drops"), 4) || !RequireSeries(TEXT("Spatter"), 5))
        return false;
    Rows = {
        {TEXT("Factory gate"), EKeys::One, TEXT("Reset arrival"), "reset"},
        {TEXT("Factory gate"), EKeys::Two, TEXT("Go to intercom"), "call"},
        {TEXT("Factory gate"), EKeys::Four, TEXT("Go to fuse box"), "box"},
        {TEXT("Factory gate"), EKeys::Five, TEXT("Restore power"), "supply"},
        {TEXT("Factory gate"), EKeys::Six, TEXT("Open gate"), "unlock"},
        {TEXT("Player"), EKeys::Three, TEXT("Game speed"), "fast"},
        {TEXT("Atmosphere"), EKeys::Eight, TEXT("Next announcement"), "pa"},
        {TEXT("Staff entrance"), EKeys::Nine, TEXT("Go to staff entrance"), "staff"},
        {TEXT("Staff entrance"), EKeys::F2, TEXT("Clear or reset carts"), "carts"},
        {TEXT("Staff entrance"), EKeys::F10, TEXT("Go to lockers"), "staffLockers"},

        {TEXT("Exterior route"), EKeys::F3, TEXT("Go to locked QC door"), "inspection"},
        {TEXT("Exterior route"), EKeys::F4, TEXT("Set up throw"), "throw"},
        {TEXT("Exterior route"), EKeys::F5, TEXT("Lower ladder"), "lower"},
        {TEXT("Exterior route"), EKeys::F6, TEXT("Go to service walkway"), "bridge"},
        {TEXT("Press hall"), EKeys::P, TEXT("Collapse walkway"), "collapse"},
        {TEXT("Press hall"), EKeys::B, TEXT("Conveyor escape"), "belt"},
        {TEXT("Graphics"), EKeys::Seven, TEXT("Fisheye"), "fisheye"},
        {TEXT("Graphics"), EKeys::Zero, TEXT("Volumetrics"), "lighting"},
        {TEXT("Night study"), EKeys::L, TEXT("Flashlight"), "torch"},
#if !UE_BUILD_SHIPPING
        {TEXT("Night study"), EKeys::Home, TEXT("Yard finish"), "yardFinish"},
        {TEXT("Night study"), EKeys::PageUp, TEXT("Umber JPEG"), "umberJPEG"},
#endif
        {TEXT("Night study"), EKeys::F7, TEXT("Staff corridor"), "ViewStaff"},
        {TEXT("Night study"), EKeys::F8, TEXT("Press floor"), "ViewPress"},
        {TEXT("Night study"), EKeys::F9, TEXT("Factory aisle"), "ViewAisle"},
        {TEXT("Workshop tests"), EKeys::G, TEXT("Vault, crawl and climb"), "practiceMove"},
        {TEXT("Workshop tests"), EKeys::Q, TEXT("Inspection terminal"), "practiceDesk"},
        {TEXT("Workshop tests"), EKeys::T, TEXT("Throwing range"), "practiceThrow"},
        {TEXT("Workshop tests"), EKeys::R, TEXT("Reaction test"), "practiceTime"},
        {TEXT("Workshop tests"), EKeys::X, TEXT("Remove kit and reset"), "reset"},
    };
    LoadSounds(TEXT("Arrival"), {"Drizzle", "Slide", "Call", "Relay", "Shift0", "Shift1"});
    LoadSounds(TEXT("Arrival/Works"), {"Plant", "Wheels"});
    LoadSounds(TEXT("Kits/ServiceAccess"), {"Rattle", "Rung", "Crack", "Landing"});
    LoadSounds(TEXT("Kits/Stamping"),
               {"Shear", "Skid", "Pipe", "Hydraulics", "Stamp", "Chain", "Tumble", "Release"});
    Rain = UGameplayStatics::SpawnSound2D(World, Sounds["Drizzle"], .59f);
    Plant = UGameplayStatics::SpawnSound2D(World, Sounds["Plant"], .24f);
    LoadSounds(TEXT("Hall"), {"Fault"});
    Field.OnImpact = [this](FVector Point, AActor *HitActor) {
        if (HitActor && HitActor==Fixtures.FindRef("TestTarget"))
        {
            Show("TestSignal",Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Status")));
            Sound("Relay");
        }
        return Strike(Point);
    };
    SetupNight();
    Worker.Setup(*this);
    // The yard table proxy includes both benches. Grip the actual tabletop.
    Worker.Rig.Traverse.LedgeInset=[](const FHitResult &Face){
        const auto *Shape=Face.GetComponent();
        return Shape && Shape->Bounds.BoxExtent.Equals(FVector(94,108,42),1.) &&
               FMath::Abs(Face.ImpactNormal.X)>.99 ? 38. : 0.;
    };
    Hiding.Setup(*this);
    for (FName Key : {FName("LinenBlock"),FName("CratesBlock"),FName("LadderBlock"),FName("GateBlock"),FName("DoorBlock")})
        Part(Key)->Tags.AddUnique("NoTraversal");
    BindStorage();
    Reset();
    Player->SetControlRotation({11, -5, 0});
#if !UE_BUILD_SHIPPING
    bReview = FParse::Param(FCommandLine::Get(), TEXT("NightReview"));
    bFinishReview = FParse::Param(FCommandLine::Get(), TEXT("FinishReview"));
    int32 Finish = 0;
    if (!bFinishReview && FParse::Value(FCommandLine::Get(), TEXT("YardFinish="), Finish))
        SetYardFinish(Finish);
    FString Target;
    if (FParse::Value(FCommandLine::Get(), TEXT("NightView="), Target))
        Visit(FName(*(FString(TEXT("View")) + Target)));
#endif
    return true;
}
void FArrival::Reset()
{
    if (Torch.IsValid()) Torch->SetVisibility(false);
    ResetRoute();
    bBox = bPower = bEntered = false;
    Phase = EGate::Locked;
    Gate = Door = Cover = NextRattle = CameraTurn = 0;
    Announcement = -1;
    Shift = 0;
    SetCarts(false);
    Hide("Watch", false);
    Part("Cover")->SetActorLocationAndRotation({-94, -555, 140}, FRotator::ZeroRotator);
    Hide("Power", true);
    Hide("Ring", true);
    Move("Breaker", {-84, -555, 118});
    MovePair("Door", 2100, 0);
    MovePair("Gate", 0, 0);
}
void FArrival::MovePair(FName Name, double X, double Y)
{
    for (FName Key : {Name, FName(*(Name.ToString() + TEXT("Block")))})
        Move(Key, {X, Y, Part(Key)->GetActorLocation().Z});
}
void FArrival::SetCarts(bool Clear)
{
    for (auto &Cart : Carts)
    {
        Cart.Progress = Clear ? 1 : 0;
        MovePair(Cart.Name, Cart.X, Cart.Side * (Clear ? 224 : 54));
    }
}
void FArrival::Supply()
{
    bBox = bPower = true;
    Hide("Power", false);
    Hide("Ring", false);
    Move("Breaker", {-84, -555, 143});
}
void FArrival::Announce()
{
    Sound(Indexed(TEXT("Shift"), Shift), .47f);
    Shift = 1 - Shift;
    Announcement = Time + 58;
}
bool FArrival::Interact(bool Use)
{
    auto Reach = [this](FVector Point, double Radius) {
        FVector Delta = Point - Eye;
        double Along = Delta | Forward;
        return Along > 0 && Along < 182 && (Delta - Forward * Along).Size() < Radius;
    };
    if (Phase == EGate::Locked && Eye.X < 0)
    {
        if (Reach({-78, -260, 141}, 43))
        {
            if (Use && bPower)
            {
                Phase = EGate::Calling;
                Answer = Time + 1.65;
                Sound("Call");
                return false;
            }
            if (Use)
                Sound("Relay", .23f);
            return true;
        }
        if (Reach({-90, -555, 138}, 54))
        {
            if (Use && !bPower)
            {
                Sound("Relay");
                if (bBox)
                    Supply();
                else
                    bBox = true;
            }
            return !bPower;
        }
    }
    if (Phase == EGate::Calling)
        return false;
    if (bEntered && Door == 0)
    {
        if (Carts[0].Progress < 1 || Carts[1].Progress < 1)
        {
            for (auto &Cart : Carts)
            {
                if (Cart.Progress > 0 || Forward.X < .12)
                    continue;
                double Depth = (Cart.X - 38 - Eye.X) / Forward.X;
                FVector Point = Eye + Forward * Depth;
                if (Depth > 0 && Depth < 165 && Point.Z > 8 && Point.Z < 172 && Point.Y * Cart.Side >= 0 &&
                    Point.Y * Cart.Side < 109)
                {
                    if (Use)
                    {
                        Cart.Progress = .001;
                        Sound("Wheels");
                    }
                    return true;
                }
            }
        }
        else if (Reach({2100, 0, 135}, 84))
        {
            if (Use)
            {
                Sound("Relay");
                Door = .01;
            }
            return !Use;
        }
    }
    if (Eye.X > 3070 && FMath::Abs(Eye.Y) < 175 && Reach({3308, 0, 144}, 93))
    {
        if (Use && Time >= NextRattle)
        {
            Sound("Release", .48f);
            NextRattle = Time + 1.2;
        }
        return Time >= NextRattle;
    }
    return false;
}
void FArrival::Animate(double Dt, FVector Pos)
{
    if (bBox && Cover < 1)
    {
        Cover = FMath::Min(1., Cover + Dt / .42);
        double Angle = 114 * Smooth(Cover);
        double Radians = FMath::DegreesToRadians(Angle);
        Part("Cover")->SetActorLocationAndRotation({-94 - 38 * sin(Radians), -593 + 38 * cos(Radians), 140},
                                                   FRotator(0, Angle, 0));
    }
    double Before = Gate;
    if (Phase == EGate::Calling && Time >= Answer)
    {
        Hide("Watch", true);
        Phase = EGate::Opening;
        Sound("Slide");
    }
    if (Phase == EGate::Opening)
    {
        Gate = FMath::Min(1., Gate + Dt / 3);
        if (Gate >= 1)
            Phase = EGate::Open;
    }
    if (Phase == EGate::Open && Pos.X > 125)
    {
        Phase = EGate::Closing;
        Sound("Slide", .47f);
    }
    if (Phase == EGate::Closing)
    {
        if (Pos.X < 85)
            Phase = EGate::Opening;
        else
        {
            Gate = FMath::Max(0., Gate - Dt / 3);
            if (Gate <= 0)
            {
                Phase = EGate::Closed;
                Sound("Relay", .42f);
            }
        }
    }
    if (!bEntered && Pos.X > 125)
    {
        bEntered = true;
        Announcement = Time + 5.5;
    }
    if (Gate != Before)
        MovePair("Gate", 0, 377 * Smooth(Gate));
    for (auto &Cart : Carts)
    {
        if (Cart.Progress <= 0 || Cart.Progress >= 1)
            continue;
        Cart.Progress = FMath::Min(1., Cart.Progress + Dt / 1.22);
        MovePair(Cart.Name, Cart.X, Cart.Side * (54 + 170 * Smooth(Cart.Progress)));
    }
    if (Door > 0 && Door < 1)
    {
        Door = FMath::Min(1., Door + Dt);
        MovePair("Door", 2100, 158 * Smooth(Door));
    }
    if (Announcement >= 0 && Time >= Announcement)
        Announce();
}
void FArrival::Weather(double Dt, FVector Pos)
{
    constexpr int Speeds[] = {697, 791, 927, 823};
    for (int i = 0; i < 4; ++i)
    {
        double Offset = Wrap(Time * Speeds[i] + i * 89, 387);
        Move(Indexed(TEXT("Drops"), i), {-.094 * Offset, .094 * Offset, -Offset});
    }
    int Frame = int(Time * 15) % 5;
    if (Frame != Splash)
    {
        for (int i = 0; i < 5; ++i)
            Hide(Indexed(TEXT("Spatter"), i), i != Frame);
        Splash = Frame;
    }
    double Inside = FMath::Abs(Pos.Y) < 350 || Pos.X > 2115 ? Smooth(Pos.X, 1880, 2220) : 0;
    if (Pos.Y < -1500)
        Inside = Smooth(Pos.X, 2400, 2720);
    Shelter += (Inside - Shelter) * FMath::Min(1., 5 * Dt);
    if (Rain.IsValid())
        Rain->SetVolumeMultiplier(.59 - .49 * Shelter);
    if (Plant.IsValid())
        Plant->SetVolumeMultiplier(.22 + .39 * Smooth(Pos.X, -1050, 2920));
    if (bEntered)
        CameraTurn = FMath::Min(1., CameraTurn + Dt / 4.5);
    Part("Camera")->SetActorRotation(FRotator(15, 32 * sin(Time * .48) - 138 * Smooth(CameraTurn), 0));
}
void FArrival::Action(FName Command)
{
#if !UE_BUILD_SHIPPING
    if (Command == "yardFinish")
    {
        const int32 Current = YardFinish == UmberSource ? DefaultYardFinish : YardFinish;
        SetYardFinish((Current+1)%4);
        return;
    }
    if (Command == "umberJPEG")
    {
        SetYardFinish(YardFinish == DefaultYardFinish ? UmberSource : DefaultYardFinish);
        return;
    }
#endif
    if (Worker.Action(Command)) return;
    if (Command.ToString().StartsWith(TEXT("practice")))
    {
        StartPractice(Command);
        return;
    }
    if (Command=="staffLockers")
    {
        DebugRoute("inspection");
        BindStorage();
        if (!Hiding.Lockers.IsEmpty())
        {
            const auto &Slot=Hiding.Lockers[0].Center;
            Place(Slot.TransformPosition({165,0,100}),Slot.Rotator().Yaw+180);
        }
        return;
    }
    if (Command=="call" || Command=="box" || Command=="staff" || Command=="carts")
        ResetPlayerActions();
    if (Command == "ViewStaff" || Command == "ViewPress" || Command == "ViewAisle")
    {
        Visit(Command);
        return;
    }
    if (Command == "inspection" || Command == "throw" || Command == "lower" || Command == "bridge" ||
        Command == "collapse" || Command == "belt")
    {
        DebugRoute(Command);
        return;
    }
    if (bReleased && (Command == "call" || Command == "box" || Command == "staff" || Command == "carts"))
        ResetRoute();
    if (Command == "reset")
    {
        Reset();
        Place({-1350, -55, 101}, -5);
        Player->SetControlRotation({11, -5, 0});
    }
    else if (Command == "call")
        Place({-221, -260, 100}, 0);
    else if (Command == "box")
        Place({-222, -555, 100}, 0);
    else if (Command == "supply" || Command == "unlock")
    {
        Supply();
        if (Command == "unlock")
            Phase = EGate::Opening;
    }
    else if (Command == "staff")
        Place({1820, -46, 100}, 0);
    else if (Command == "carts")
    {
        bool Clear = Carts[0].Progress < 1 || Carts[1].Progress < 1;
        if (!Clear)
        {
            Place({1820, -46, 100}, 0);
            Door = 0;
            MovePair("Door", 2100, 0);
        }
        SetCarts(Clear);
    }
    else if (Command == "pa")
        Announce();
    if (Command == "reset" || Command == "call" || Command == "box" || Command == "staff" || Command == "unlock")
        bOpen = false;
}
void FArrival::Play(double Dt)
{
#if !UE_BUILD_SHIPPING
    if (bFinishReview) FinishReviewStep();
    else if (bReview) ReviewStep();
#endif
    BindStorage();
    if (Worker.Rig.Third)
    {
        Eye=Camera->GetComponentLocation();
        View=Player->GetControlRotation();
        Forward=View.Vector();
    }
    const bool InLocker=Hiding.bHidden || Hiding.Transition>=0;
    if (Movement->IsFalling()) Pressed.Remove(EKeys::C);
    if (!bLocked)
        Locomotion(Dt,InLocker || Worker.Rig.Traverse.Active());
    Worker.Update(Dt,bLocked || InLocker,PracticeTime>=0);
    FVector Pos = Pawn->GetActorLocation();
    Animate(Dt, Pos);
    Weather(Dt, Pos);
    if (bOpen)
    {
        Pressed.Reset();
        Held.Reset();
    }
    const bool AtLocker=UpdateHiding(Dt);
    FString Caption=Route(Dt,Pos);
    const bool Concealed=bLocked || Hiding.bHidden || Hiding.Transition>=0;
    const bool Blocked=bOpen || Concealed || Worker.Rig.Traverse.Active() || InLocker;
    if (!bLocked && Field.Busy() && !Field.bHeld) Field.Update(Dt);
    else if (!Blocked && !AtLocker && Caption.IsEmpty()) Caption=Field.Update(Dt);
    Worker.Animate(Dt,Concealed);
    Hide("Aim",Blocked || Worker.Rig.Third);
    if (AtLocker && !bOpen && Hiding.Transition<0)
        Caption=TEXT("E");
    else if (Blocked)
        Caption.Reset();
    else if (Caption.IsEmpty() && !Field.Busy() && Interact(Hit(EKeys::E)))
        Caption = TEXT("E");
    if (!Fixtures.IsEmpty())
        Station.Update(Dt,Blocked || Field.Busy());
    if (!bOpen && PracticeTime>=0)
    {
        if (bLocked || InLocker) { PracticeTime=-1; Practice={}; }
        else Practice.TickPractice(*this,PracticeTime,Dt);
    }
    Prompt(Caption,bOpen ? -1 : PracticeTime>=0 ? Practice.Remaining : Rescue.Remaining);
}
