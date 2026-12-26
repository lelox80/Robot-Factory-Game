#include "SMillOrbit.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"

bool SMillOrbit::TestGestures()
{
    if (!Session || !Session->bTesting) return false;
    const FGeometry G = GetCachedGeometry();
    int32 Total = 0, Failed = 0;
    auto Expect = [&](bool Ok, const TCHAR* What)
    {
        ++Total;
        if (Ok) return;
        ++Failed;
        UE_LOG(LogTemp, Error, TEXT("Mill orbit failed: %s (items %d, selected %d, %s)"),
            What, Session->Plan.Items.Num(), Session->Selected, *Session->Message);
    };
    auto Matches = [&](const FMillPlan& Expected)
    {
        return FMillPlan::StaticStruct()->CompareScriptStruct(&Expected, &Session->Plan, 0);
    };
    const TSet<FKey> Released;
    auto DragAt = [&](FVector2f A, FVector2f B, FKey Key = EKeys::LeftMouseButton)
    {
        const TSet<FKey> Held = {Key};
        const FVector2D From = G.LocalToAbsolute(A), To = G.LocalToAbsolute(B);
        OnMouseButtonDown(G, FPointerEvent(0, From, From, Held, Key, 0, FModifierKeysState()));
        OnMouseMove(G, FPointerEvent(0, To, From, Held, FKey(), 0, FModifierKeysState()));
        OnMouseButtonUp(G, FPointerEvent(0, To, To, Released, Key, 0, FModifierKeysState()));
    };
    auto Shortcut = [&](FKey Key)
    {
        const FModifierKeysState Ctrl(false, false, true, false, false, false, false, false, false);
        OnKeyDown(G, FKeyEvent(Key, Ctrl, 0, false, 0, 0));
    };

    Session->Blank();
    Frame();
    DragAt(Project({1000, 1100, 0}), Project({0, 100, 0}));
    const int32 Left = Session->Selected;
    const auto* Room = Session->Current();
    Expect(Room && Room->IsRoom() && Room->X == 0 && Room->Y == 100 &&
        Room->W == 1000 && Room->D == 1000 && Room->H == 400, TEXT("Reverse room drag on ground plane"));
    Session->Use(TEXT("Room"));
    DragAt(Project({1000, 100, 0}), Project({1800, 1100, 0}));
    Room = Session->Current();
    Expect(Room && Room->IsRoom() && Room->X == 1000 && Room->Y == 100 &&
        Room->W == 800 && Room->D == 1000 && Session->Plan.Items.Num() == 2, TEXT("Adjoining room"));
    Frame();
    Session->Use(TEXT("Select"));
    const auto Inside = Project({500, 600, 200});
    DragAt(Inside, Inside);
    Expect(Left && Session->Selected == Left, TEXT("Pick first room after clearing selection"));
    if (const auto* Selected = Session->Current())
    {
        const auto Handle = Grip(*Selected);
        DragAt(Handle, Handle + (Project({500, 600, 600}) - Project({500, 600, 400})));
    }
    Room = Session->Plan.Find(Left);
    Expect(Room && Room->H == 600 && Room->Z == 0 && Room->W == 1000 && Room->D == 1000,
        TEXT("Raise roof two metres while retaining floor and footprint"));

    Session->Use(TEXT("Door"));
    const auto Wall = Project({1000, 600, 100});
    DragAt(Wall, Wall);
    const int32 DoorId = Session->Selected;
    const auto* Door = Session->Current();
    Expect(Door && Door->Kind == TEXT("Door") && Door->X == 1000 && Door->Y == 520 &&
        Door->W == 0 && Door->D == 160, TEXT("Centred door on shared wall"));
    const FMillPlan BeforeSlide = Session->Plan;
    DragAt(Wall, Project({1000, 750, 100}));
    Door = Session->Plan.Find(DoorId);
    Expect(Door && Door->X == 1000 && Door->Y == 670 && Door->D == 160 &&
        Session->Plan.Items.Num() == 3, TEXT("Slide the same door 150 cm along the shared wall"));
    const FMillPlan AfterSlide = Session->Plan;
    Session->Use(TEXT("Room"));
    DragAt(Project({100, 200, 0}), Project({700, 800, 0}));
    Expect(Matches(AfterSlide), TEXT("Overlapping room leaves plan and IDs untouched"));
    Shortcut(EKeys::Z);
    Expect(Matches(BeforeSlide), TEXT("Ctrl+Z skips rejected room and undoes door slide"));
    Shortcut(EKeys::Y);
    Expect(Matches(AfterSlide), TEXT("Ctrl+Y restores door slide"));

    Session->Use(TEXT("Shaft"));
    DragAt(Project({200, 300, 0}), Project({500, 700, 0}));
    const int32 ShaftId = Session->Selected;
    const auto* Shaft = Session->Current();
    Expect(Shaft && Shaft->Kind == TEXT("Shaft") && Shaft->X == 200 && Shaft->Y == 300 &&
        Shaft->W == 300 && Shaft->D == 400 && Shaft->H == 400, TEXT("Draw non-default shaft footprint"));
    Session->Use(TEXT("Select"));
    DragAt(Project({350, 500, 200}), Project({500, 600, 200}));
    Shaft = Session->Plan.Find(ShaftId);
    Expect(Shaft && Session->Selected == ShaftId && Shaft->X == 350 && Shaft->Y == 400 &&
        Shaft->W == 300 && Shaft->D == 400 && Shaft->Z == 0 && Shaft->H == 400,
        TEXT("Pick shaft inside room and translate on both axes"));
    DragAt(Project({650, 800, 0}), Project({750, 900, 0}));
    Shaft = Session->Plan.Find(ShaftId);
    Expect(Shaft && Shaft->X == 350 && Shaft->Y == 400 && Shaft->W == 400 && Shaft->D == 500,
        TEXT("Resize shaft from projected floor corner"));

    if(Shaft&&Shaft->Kind==TEXT("Shaft"))
    {
        const auto Point=Grip(*Shaft);
        DragAt(Point,Point+Project({0,0,600})-Project({0,0,400}));
        Expect(Session->Current()&&Session->Current()->H==600,TEXT("Shaft height uses the same elevation grip"));
        Shortcut(EKeys::Z);
        Expect(Session->Current()&&Session->Current()->H==400,TEXT("Undo shaft height"));
    }
    const FMillPlan BeforeCamera = Session->Plan;
    const FVector2f Centre = Size * .5f;
    const float OldYaw = Yaw, OldPitch = Pitch, OldZoom = Zoom;
    DragAt(Centre, Centre + FVector2f(48, 24), EKeys::RightMouseButton);
    Expect(Yaw != OldYaw && Pitch != OldPitch, TEXT("Right drag orbits on both axes"));
    const FVector Probe(600, 700, 400);
    const auto BeforePan = Project(Probe);
    const FVector2f Delta(25, -30);
    DragAt(Centre, Centre + Delta, EKeys::MiddleMouseButton);
    Expect(Project(Probe).Equals(BeforePan + Delta, .1f), TEXT("Middle drag pans in screen units"));
    const FVector2f Anchor = Centre + FVector2f(75, 35);
    const FVector Ground = Plane(Anchor, 0);
    const FVector2D WheelAt = G.LocalToAbsolute(Anchor);
    OnMouseWheel(G, FPointerEvent(0, WheelAt, WheelAt, Released, EKeys::MouseWheelAxis, 1, FModifierKeysState()));
    Expect(Zoom > OldZoom && Project(Ground).Equals(Anchor, .1f), TEXT("Wheel zoom keeps cursor on the same spot"));
    Expect(Plane(Project(Probe), Probe.Z).Equals(Probe, .1), TEXT("Upper plane round trip after camera changes"));
    const auto CameraFocus=Plane(Centre,0);
    DragAt(Centre,Centre+FVector2f(20,-8),EKeys::RightMouseButton);
    Expect(Project(CameraFocus).Equals(Centre,.1f),TEXT("Orbit keeps zoomed focus on active plane"));
    Expect(Matches(BeforeCamera), TEXT("Navigation preserves plan"));

    Session->Storey(400);
    Session->Use(TEXT("Room"));
    DragAt(Project({1100, 350, 400}), Project({1500, 850, 400}));
    Room = Session->Current();
    Expect(Room && Room->IsRoom() && Room->X == 1100 && Room->Y == 350 &&
        Room->Z == 400 && Room->W == 400 && Room->D == 500, TEXT("Draw upstairs after orbit, pan and zoom"));
    Shortcut(EKeys::Z);
    Expect(Session->Z == 400 && Matches(BeforeCamera), TEXT("Undo upstairs keeps the active storey"));

    Yaw = OldYaw;
    Pitch = OldPitch;
    Session->Example();
    Frame();
    UE_LOG(LogTemp, Display, TEXT("Mill orbit gestures %s (%d checks, %d failed)"),
        Failed ? TEXT("FAILED") : TEXT("PASSED"), Total, Failed);
    return Failed == 0;
}
