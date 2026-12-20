#include "Arrival.h"
#include "Components/AudioComponent.h"

using namespace Factory;

bool FArrival::Setup()
{
    if (!Require({"Watch", "Cover",     "Power",   "Ring",       "Breaker",     "Door",        "DoorBlock",
                  "Gate",  "GateBlock", "Linen",   "LinenBlock", "Crates",      "CratesBlock", "Camera",
                  "Stone", "Guard",     "Release", "Ladder",     "LadderBlock", "Latch",       "BridgeFloor",
                  "DeckA", "DeckB",     "Ram",     "Flakes"}) ||
        !RequireSeries(TEXT("Arc"), 32) || !RequireSeries(TEXT("Tread"), 30) || !RequireSeries(TEXT("Blank"), 4) ||
        !RequireSeries(TEXT("Drawn"), 4) || !RequireSeries(TEXT("Drops"), 4) || !RequireSeries(TEXT("Spatter"), 5))
        return false;
    Rows = {
        {TEXT("Werkstor"), EKeys::One, TEXT("Ankunft zurücksetzen"), "reset"},
        {TEXT("Werkstor"), EKeys::Two, TEXT("Zur Sprechanlage"), "call"},
        {TEXT("Werkstor"), EKeys::Four, TEXT("Zum Sicherungskasten"), "box"},
        {TEXT("Werkstor"), EKeys::Five, TEXT("Strom wiederherstellen"), "supply"},
        {TEXT("Werkstor"), EKeys::Six, TEXT("Tor öffnen"), "unlock"},
        {TEXT("Spieler"), EKeys::Three, TEXT("Spieltempo"), "fast"},
        {TEXT("Atmosphäre"), EKeys::Eight, TEXT("Nächste Durchsage"), "pa"},
        {TEXT("Personal"), EKeys::Nine, TEXT("Zum Mitarbeitereingang"), "staff"},
        {TEXT("Personal"), EKeys::F2, TEXT("Rollwagen wegräumen / zurück"), "carts"},

        {TEXT("Fassadenweg"), EKeys::F3, TEXT("Zur gesperrten Prüfung"), "inspection"},
        {TEXT("Fassadenweg"), EKeys::F4, TEXT("Steinwurf vorbereiten"), "throw"},
        {TEXT("Fassadenweg"), EKeys::F5, TEXT("Leiter herunterlassen"), "lower"},
        {TEXT("Fassadenweg"), EKeys::F6, TEXT("Zum Wartungssteg"), "bridge"},
        {TEXT("Pressenhalle"), EKeys::P, TEXT("Steg kippen"), "collapse"},
        {TEXT("Pressenhalle"), EKeys::B, TEXT("Rettung am Band"), "belt"},
        {TEXT("Grafik"), EKeys::Seven, TEXT("Fisheye"), "fisheye"},
        {TEXT("Grafik"), EKeys::Zero, TEXT("Volumetrik"), "lighting"},
    };
    LoadSounds(TEXT("Arrival"), {"Drizzle", "Slide", "Call", "Relay", "Shift0", "Shift1"});
    LoadSounds(TEXT("Arrival/Works"), {"Plant", "Wheels"});
    LoadSounds(TEXT("Kits/ServiceAccess"), {"Cast", "Impact", "Rattle", "Rung", "Crack", "Landing"});
    LoadSounds(TEXT("Kits/Stamping"),
               {"Shear", "Skid", "Pipe", "Hydraulics", "Stamp", "Chain", "Tumble", "Release"});
    Rain = UGameplayStatics::SpawnSound2D(World, Sounds["Drizzle"], .59f);
    Plant = UGameplayStatics::SpawnSound2D(World, Sounds["Plant"], .24f);
    StoneSpawn = Part("Stone")->GetActorLocation();
    StoneScale = Part("Stone")->GetActorScale3D();
    Reset();
    Player->SetControlRotation({11, -5, 0});
    return true;
}
void FArrival::Reset()
{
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
        Place({-1350, -55, 101}, -5);
        Player->SetControlRotation({11, -5, 0});
        Reset();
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
    if (!bLocked)
        Locomotion(Dt);
    FVector Pos = Pawn->GetActorLocation();
    Animate(Dt, Pos);
    Weather(Dt, Pos);
    if (bOpen)
    {
        Pressed.Reset();
        Held.Reset();
    }
    FString Caption = Route(Dt, Pos);
    Hide("Aim", bOpen || bLocked);
    if (bOpen || bLocked)
        Caption.Reset();
    else if (Caption.IsEmpty() && Interact(Hit(EKeys::E)))
        Caption = TEXT("E");
    Prompt(Caption, bOpen ? -1 : Window);
}
