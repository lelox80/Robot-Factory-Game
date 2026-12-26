#include "SMillOrbit.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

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
    auto DragAt = [&](FVector2f A, FVector2f B, FKey Key = EKeys::LeftMouseButton,bool Shift=false)
    {
        const TSet<FKey> Held = {Key};
        const FModifierKeysState Mods(Shift,false,false,false,false,false,false,false,false);
        const FVector2D From = G.LocalToAbsolute(A), To = G.LocalToAbsolute(B);
        OnMouseButtonDown(G, FPointerEvent(0, From, From, Held, Key, 0, Mods));
        OnMouseMove(G, FPointerEvent(0, To, From, Held, FKey(), 0, Mods));
        OnMouseButtonUp(G, FPointerEvent(0, To, To, Released, Key, 0, Mods));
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

    const auto Original=*Controls;
    Controls->bInvertOrbitX=true;
    Controls->bInvertOrbitY=true;
    Controls->bInvertPanX=true;
    Controls->bInvertPanY=true;
    Controls->bInvertZoom=true;
    Controls->OrbitSpeed=.5f;Controls->PanSpeed=1.5f;Controls->ZoomSpeed=2.f;
    FConfigFile Saved;
    Controls->Save(Saved);
    const auto Ini=FPaths::ProjectSavedDir()/(TEXT("MillControls-")+FGuid::NewGuid().ToString()+TEXT(".ini"));
    const bool Written=Saved.Write(Ini,false);
    FConfigFile Read;
    if(Written)Read.Read(Ini);
    *Controls=Original;
    Controls->Load(Read);
    if(Written)IFileManager::Get().Delete(*Ini);
    Expect(Written&&Controls->bInvertZoom&&Controls->bInvertOrbitX&&Controls->bInvertOrbitY&&
        Controls->bInvertPanX&&Controls->bInvertPanY&&Controls->OrbitSpeed==.5f&&
        Controls->PanSpeed==1.5f&&Controls->ZoomSpeed==2.f,TEXT("Camera preferences survive disk round trip"));
    const auto StartYaw=Yaw,StartPitch=Pitch;
    DragAt(Centre,Centre+FVector2f(20,20),EKeys::RightMouseButton);
    // Slate converts the event through absolute screen coordinates. Compare
    // deltas well below one screen pixel, allowing float roundoff at desktop scale.
    UE_LOG(LogTemp,Display,TEXT("Mill camera reversed yaw %.9f pitch %.9f"),Yaw-StartYaw,Pitch-StartPitch);
    Expect(FMath::IsNearlyEqual(Yaw,StartYaw-.08f,1.e-5f)&&FMath::IsNearlyEqual(Pitch,StartPitch-.07f,1.e-5f),
        TEXT("Reverse both orbit axes with half speed"));
    const auto StartPan=Pan;
    DragAt(Centre,Centre+Delta,EKeys::MiddleMouseButton);
    Expect(Pan.Equals(StartPan-Delta*1.5f,.1f),TEXT("Inverted pan with independent speed"));
    const auto StartZoom=Zoom;
    OnMouseWheel(G,FPointerEvent(0,WheelAt,WheelAt,Released,EKeys::MouseWheelAxis,1,FModifierKeysState()));
    UE_LOG(LogTemp,Display,TEXT("Mill camera reversed zoom ratio %.9f"),Zoom/StartZoom);
    Expect(FMath::IsNearlyEqual(Zoom/StartZoom,1.f/(1.17f*1.17f),1.e-5f),TEXT("Reversed wheel zoom and sensitivity"));
    Controls->bInvertOrbitY=false;
    const auto Mixed=Controls->OrbitDelta({10,10});
    Expect(Mixed.X==-5&&Mixed.Y==5&&Matches(BeforeCamera),TEXT("Independent camera axes leave geometry alone"));
    *Controls=Original;
    Yaw=OldYaw;Pitch=OldPitch;
    Session->Blank();
    Session->Storey(0);
    Session->Use(TEXT("Room"));
    Session->Commit(Session->NewItem({0,0},{1000,1200}));
    Session->Use(TEXT("Room"));
    Session->Commit(Session->NewItem({1000,0},{2000,1200}));
    Frame();
    auto ClickWall=[&](const TCHAR* Kind,FVector Point,bool Free=false)
    {
        Session->Use(Kind);
        DragAt(Project(Point),Project(Point),EKeys::LeftMouseButton,Free);
    };
    ClickWall(TEXT("Ladder"),{1000,300,190});
    const auto* Ladder=Session->Current();
    Expect(Ladder&&Ladder->bMounted&&Ladder->Turn==0&&Ladder->X==1000&&Ladder->Y==260&&Ladder->H==380,
        TEXT("Ladder snaps facing room and fits ceiling"));
    ClickWall(TEXT("Vent"),{1000,800,75},true);
    Expect(Session->Current()&&!Session->Current()->bMounted,TEXT("Shift places a free duct on a wall click"));
    Session->Undo();
    ClickWall(TEXT("Vent"),{1000,800,75});
    const auto* Duct=Session->Current();
    Expect(Duct&&Duct->bMounted&&Duct->Turn==0&&Duct->X==1000&&Duct->Y==725&&Duct->Lift==0,
        TEXT("Wall click auto-snaps floor duct at correct centre"));
    if(Duct&&Duct->bMounted)
    {
        const auto Point=Grip(*Duct);
        DragAt(Point,Point+Project({0,0,100})-Project({0,0,0}));
        Expect(Session->Current()&&Session->Current()->Lift==100,TEXT("Sill grip raises vent and opening"));
        const auto From=Project({1100,800,175});
        DragAt(From,Project({1100,900,175}));
        Expect(Session->Current()&&Session->Current()->Y==825&&Session->Current()->Lift==100,
            TEXT("Elevated duct slides on its wall"));
        Session->Rotate();
        Expect(Session->Current()&&Session->Current()->Turn==2&&Session->Current()->Right()==1000,
            TEXT("Flip through shared wall keeps the same opening"));
        const auto End=Project({900,900,175});
        DragAt(End,End+FVector2f(-80,20),EKeys::LeftMouseButton,true);
        Expect(Session->Current()&&!Session->Current()->bMounted&&!Session->Current()->Lift,
            TEXT("Shift drag detaches a raised duct"));
        Session->Undo();
    }
    const auto Layout=Session->Plan;
    ClickWall(TEXT("Vent"),{500,0,175});
    Expect(Session->Current()&&Session->Current()->bMounted&&Session->Current()->Turn==1&&
        Session->Current()->Y==0&&Session->Current()->Lift==100,TEXT("Horizontal wall auto-rotates a raised duct"));
    Session->Undo();
    Expect(Matches(Layout),TEXT("Undo restores wall attachments"));
    Session->Use(TEXT("Partition"));
    Session->Commit(Session->NewItem({100,500},{900,500}));
    ClickWall(TEXT("Ladder"),{500,510,190});
    Expect(Session->Current()&&Session->Current()->bMounted&&Session->Current()->Y==510&&
        Session->Current()->Turn==1,TEXT("Ladder snaps perpendicular to interior wall"));
    Session->Undo();Session->Undo();
    Expect(Matches(Layout),TEXT("Undo temporary partition and attachment"));
    Session->Blank();
    Session->Use(TEXT("Polygon"));
    for(auto P:TArray<FVector>{{0,0,0},{1000,0,0},{1000,400,0},{500,400,0},{500,800,0},{0,800,0},{0,0,0}})
        DragAt(Project(P),Project(P));
    Expect(Session->Current()&&Session->Current()->Sides()==6,TEXT("Draw a concave room at projected corners"));
    Session->Use(TEXT("Route"));Session->RouteLift=150;
    DragAt(Project({250,250,150}),Project({250,250,150}));
    DragAt(Project({750,250,150}),Project({750,250,150}));
    Expect(Session->Plan.Items.Num()==2&&Session->Plan.Items.Last().Kind==TEXT("DuctRun")&&
        Session->Plan.Items.Last().Lift==150&&Session->Plan.Items.Last().Y==175,TEXT("Route tracks the elevated sill plane"));
    Session->Plan=Layout;Session->RouteLift=0;
    Session->Select(Session->Plan.NextId-1);
    Frame();
    UE_LOG(LogTemp, Display, TEXT("Mill orbit gestures %s (%d checks, %d failed)"),
        Failed ? TEXT("FAILED") : TEXT("PASSED"), Total, Failed);
    return Failed == 0;
}
