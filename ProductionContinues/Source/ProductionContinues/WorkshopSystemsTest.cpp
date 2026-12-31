#include "Workshop.h"
#include "FactoryStation.h"
#include "Camera/CameraActor.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FWorkshop::TestSystems(int Step)
{
    auto& S=Systems;
    auto& Remote=S.Remote;
    auto& Bay=S.Patch;
    auto& Scope=S.Scope;
    static FVector MountAtStart,ParkedAtRelay;
    const bool Screens=FParse::Param(FCommandLine::Get(),TEXT("FactoryShots"));
    auto Shot=[&](const TCHAR* Name,bool UI=false){
        if (Screens) FScreenshotRequest::RequestScreenshot(FString(TEXT("Systems-"))+Name,UI,false);
    };
    using EControl=FVideoInstrument::EControl;
    auto Aim=[&](int Unit,FVector2D Pixel,double Depth=0.){
        Player->SetControlRotation((S.Panels[Unit].WorldPoint(Pixel,Depth)-Eye).Rotation());
    };
    auto Control=[&](int Unit,EControl Key=EControl::Lever){
        const auto& Face=S.Video[Unit/3];
        Aim(Unit,Face.Target(Key),Face.Depth(Key));
    };
    auto Scroll=[&](bool Up)
    {
        // Exercise the same digital pulses and axis event as the engine viewport.
        // No shortcut to the scope's state, and the two events must not double-step.
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        const auto Key=Up?EKeys::MouseScrollUp:EKeys::MouseScrollDown;
        const auto Stamp=FPlatformTime::Cycles64();
        Player->InputKey(FInputKeyEventArgs(nullptr,Device,Key,IE_Pressed,Stamp));
        Player->InputKey(FInputKeyEventArgs(nullptr,Device,Key,IE_Released,Stamp));
        Player->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::MouseWheelAxis,Up?1.f:-1.f,1.f/45,1,Stamp));
    };
    // Exercise the actual controller path. Directly adding R to Pressed
    // bypassed DebugExecBindings, which used to reload the entire world.
    static FVector OperatorPosition;
    if (Step==940 || Step==1133)
    {
        OperatorPosition=Pawn->GetActorLocation();
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        const auto Stamp=FPlatformTime::Cycles64();
        Expect(Player->PlayerInput && !Player->PlayerInput->DebugExecBindings.ContainsByPredicate(
            [](const FKeyBind& B){return B.Key==EKeys::R && B.Command.Contains(TEXT("RestartLevel"));}),
            TEXT("No R debug binding may reload this world"));
        Player->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::R,IE_Pressed,Stamp));
        Player->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::R,IE_Released,Stamp));
    }
    if (Step==941 || Step==1134) Expect(Hit(EKeys::R),TEXT("Real controller R reaches the active station"));
    if (Step==972 || Step==1135) Expect(Pawn->GetActorLocation().Equals(OperatorPosition,1.),
        TEXT("R keeps the operator in place"));
    auto Left=[&](){ Pressed.Add(EKeys::LeftMouseButton); };
    auto Right=[&](){ Pressed.Add(EKeys::RightMouseButton); };
    auto Connect=[&](int J,int Slot,int Dest){
        if (J==0) Aim(2,Bay.Socket(false,Slot),Bay.SocketDepth());
        if (J==6) Left();
        if (J==9) Aim(2,Bay.Socket(true,Dest),Bay.SocketDepth());
        if (J==15) Left();
    };
    if (Step==5)
    {
        MountAtStart=S.Watch.BodyCenter();
        Expect(bPeaceful,TEXT("Friendly guard without a debug override"));
        Expect(S.Ready() && S.Watch.Enabled() && !Scope.Solved() && !Bay.Solved() &&
            !Bay.Open() && !Remote.Active(),TEXT("Systems cold start"));
        Expect(FString(RetroFilterName())==TEXT("PS1 Balanced 432p"),TEXT("Balanced by default"));
        TSet<FKey> Keys;
        for (const auto& Row:Rows) Keys.Add(Row.Key);
        Expect(Keys.Num()==Rows.Num(),TEXT("Unique F1 shortcuts across all Workshop groups"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==9) Pressed.Add(EKeys::Insert);
    if (Step==25) Aim(0,{330,221});
    if (Step==35) Left();
    if (Step==42)
    {
        Expect(S.Watch.Enabled() && !S.Second,TEXT("Picture tube is not a switch"));
        Control(0,EControl::Previous);
    }
    if (Step==47) Pressed.Add(EKeys::E);
    if (Step==50)
    {
        Expect(S.Second && S.Watch.Enabled() && S.DockWatch.Enabled(),TEXT("PREV wraps from the bench to the dock"));
        Expect(S.Video[0].KeyDepth(0)<9.1 && S.Video[0].KeyDepth(1)>10.,
            TEXT("Only the physical PREV cap moves on E"));
        Shot(TEXT("Previous"),true);
    }
    if (Step==53) Left();
    if (Step==56) Expect(!S.Second,TEXT("Repeat PREV steps back from the dock"));
    if (Step==64) { Aim(0,{512,400}); }
    if (Step==69)
    {
        Expect(S.Video[0].KeyDepth(0)>10.,TEXT("PREV springs back without changing feed"));
        Shot(TEXT("CRT"));
    }
    if (Step==72) { Shot(TEXT("Video")); Control(0); }
    if (Step==79)
    {
        Expect(!bOpen && S.Watch.Alarm(),TEXT("CCTV acquires the exposed operator"));
        if (FApp::CanEverRender()) Expect(S.Watch.Feed()!=nullptr,TEXT("Local CCTV has live video"));
        Shot(TEXT("Camera"));
    }
    if (Step==82) Left();
    if (Step==86)
    {
        Expect(!S.Watch.Enabled() && !S.Watch.Alarm() && !S.Watch.Feed(),TEXT("Isolate cuts vision and signal"));
        Left();
    }
    if (Step==89)
    {
        Expect(S.Watch.Enabled(),TEXT("Power restored"));
        FHitResult Hit;
        const FVector Towards=(S.Watch.Eye()-Eye).GetSafeNormal();
        World->SweepSingleByChannel(Hit,Eye,S.Watch.Eye()+Towards*35,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(5),FCollisionQueryParams(NAME_None,false,Pawn));
        Expect(Hit.GetActor() && Field.OnImpact(Hit.ImpactPoint,Hit.GetActor()) && S.Watch.Broken(),
            TEXT("Real projectile collision with camera casing breaks video"));
        Expect(S.Watch.SparkCount()>0,TEXT("Impact flashes at the broken camera"));
        Player->SetControlRotation((S.Watch.Eye()-Eye-FVector(0,0,40)).Rotation());
        S.Watch.Toggle();
        Expect(!S.Watch.Enabled(),TEXT("Power cannot repair the broken lens"));
    }
    if (Step==96) Shot(TEXT("Impact"));
    if (Step==98) S.Jump(3,false);
    if (Step==106) Control(3);
    if (Step==114) Left();
    if (Step==117)
    {
        Expect(Remote.Active() && !Bay.Solved() && !Scope.Solved() && !Bay.Open(),
            TEXT("Cold console controls the guard with both puzzles untouched"));
        Expect(S.Watch.Dangling() && S.Watch.BodyCenter().Z<MountAtStart.Z-45.,
            TEXT("Broken unit drops and hangs below its mount"));
        S.Jump(2,false);
    }
    if (Step==125) Aim(2,Bay.Socket(false,0),Bay.SocketDepth());
    if (Step==131) Left();
    if (Step==134)
    {
        Expect(!Bay.Holding() && Bay.Connected()==0 && !Bay.Opening() && !Bay.Open(),TEXT("Patch interlock"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==137) Pressed.Add(EKeys::Delete);
    if (Step==145) Aim(1,{512,400});
    if (Step==150) { Shot(TEXT("Signal")); Scroll(true); }
    if (Step==152)
    {
        Expect(Scope.Value(0)==2 && Scope.Value(1)==4 && Scope.Value(2)==3,TEXT("No dial under reticle"));
        Aim(1,Scope.Target(0),Scope.DialDepth());
    }
    if (Step==156) Left();
    if (Step==159)
        Expect(Scope.Value(0)==2 && Scope.Focused()==0,TEXT("Looking at a knob requires wheel input"));
    if (Step==159 || Step==162 || Step==185 || Step==188) Scroll(true);
    if (Step==167) { Expect(Scope.Value(0)==Scope.Goal(0),TEXT("Positive detents turn the selected shaft")); Aim(1,Scope.Target(1),Scope.DialDepth()); }
    if (Step==174 || Step==177) Scroll(false);
    if (Step==179)
    {
        Expect(Scope.Value(1)==Scope.Goal(1),TEXT("Reverse wheel turns phase backwards"));
        Aim(1,Scope.Target(2),Scope.DialDepth());
    }
    if (Step==184) Shot(TEXT("Dial"),true);
    if (Step==190) Aim(1,{512,400});
    if (Step==196)
    {
        Expect(Scope.Solved() && !Bay.Solved(),TEXT("Three dials lock without bypassing the cabinet"));
        Shot(TEXT("Locked"));
    }
    if (Step==198) S.Jump(2,false);
    if (Step==203) Aim(2,{512,400});
    if (Step==208)
    {
        Expect(!Bay.Open() && !Bay.Opening() && !Bay.Holding(),TEXT("Signal enables latch but cabinet remains shut"));
        Shot(TEXT("Closed"));
        Pressed.Add(EKeys::E);
    }
    if (Step==211) Aim(2,Bay.Socket(false,0),Bay.SocketDepth());
    if (Step==218) { Left(); Shot(TEXT("Opening")); }
    if (Step==224)
    {
        Expect(Bay.Opening() && !Bay.Open() && !Bay.Holding(),TEXT("Door blocks live contacts throughout the swing"));
        Aim(2,{512,400});
    }
    if (Step==241)
    {
        Expect(Bay.Open() && !Bay.Holding(),TEXT("Latch releases both leaves"));
        Shot(TEXT("Patch"));
    }
    Connect(Step-262,0,0);
    if (Step==280) { Expect(Bay.Failed() && Bay.Connected()==0,TEXT("Wrong cable rejected")); Shot(TEXT("Fault")); }
    if (Step==282) Aim(2,Bay.Socket(false,1),Bay.SocketDepth());
    if (Step==288) Left();
    if (Step==290) { Expect(Bay.Holding(),TEXT("Grab cable")); Right(); }
    if (Step==292) Expect(!Bay.Holding(),TEXT("Cancel lead with right click"));
    for (int I=0;I<3;++I) Connect(Step-294-20*I,I,Bay.Destination(I));
    if (Step==316) Shot(TEXT("Routing"));
    if (Step==324) Shot(TEXT("Holding"),true);
    if (Step==356)
    {
        Expect(Bay.Solved(),TEXT("All three leads complete the independent cabinet"));
        Shot(TEXT("Powered"));
    }
    if (Step==361) S.Jump(3,false);
    if (Step==364) Control(3,EControl::Dock);
    if (Step==368) Left();
    if (Step==370) Control(3);
    if (Step==380)
    {
        Expect(World->LineTraceTestByChannel(Eye,S.Supply->GetActorLocation(),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Pawn)),TEXT("Supply locker closed before reset"));
        Shot(TEXT("Link"));
    }
    if (Step==382) Left();
    if (Step==388)
    {
        Expect(Remote.HasOptics() && !Remote.TypeA(),TEXT("Physical selector picks R04 and CCD optics"));
        Expect(Remote.Active() && Player->GetViewTarget()==Remote.View() && Player->IsMoveInputIgnored() &&
            Player->GetPawn()==Pawn,TEXT("Remote view retains operator possession"));
        if (FApp::CanEverRender()) Expect(Remote.HasExitHint(),TEXT("Crawler view shows the exit key"));
        Shot(TEXT("Crawler"),true);
        Pressed.Add(EKeys::E);
    }
    static FRotator CrawlerAim;
    if (Step==389)
    {
        CrawlerAim=Remote.View()->GetActorRotation();
        Remote.Look(160,20);
    }
    if (Step==391)
    {
        const auto Turn=(Remote.View()->GetActorRotation()-CrawlerAim).GetNormalized();
        Expect(FMath::IsNearlyEqual(Turn.Yaw,89.6,.1) && FMath::IsNearlyEqual(Turn.Pitch,11.2,.1) &&
               !Remote.Detects(TEXT("RELAY")),TEXT("Faster horizontal and vertical look drops the offscreen relay"));
        Remote.Look(-160,-20);
    }
    if (Step==392) Expect(!Remote.Restored(),TEXT("Relay out of reach"));
    if (Step>392 && Step<492) Held.Add(EKeys::W);
    if (Step==441)
    {
        if (FApp::CanEverRender()) Expect(Remote.Detects(TEXT("RELAY")) && Remote.Markers()<=3,TEXT("Crawler resolves the visible relay with bounded labels"));
        Shot(TEXT("Duct"),true);
    }
    // Park within reach and use E on CONTROL again. The same key must not also trip the relay.
    if (Step==481) Pressed.Add(EKeys::R);
    if (Step==484) Control(3);
    if (Step==487) Pressed.Add(EKeys::E);
    if (Step==490)
    {
        Expect(Remote.Active() && !Remote.Restored(),TEXT("Re-entering at the relay does not consume E twice"));
        Shot(TEXT("Relay"),true);
    }
    if (Step==492)
    {
        Expect(Remote.Active() && FVector::Dist2D(Remote.Location(),Remote.Objective())<105 &&
            FVector::Dist2D(Remote.Location(),Remote.Objective())>=79 &&
            FVector::Dist2D(Pawn->GetActorLocation(),S.Panels[3].Glass->GetActorLocation())<115,
            TEXT("Crawler traverses intake while human remains at desk"));
        Pressed.Add(EKeys::E);
    }
    if (Step==498) { Expect(Remote.Restored(),TEXT("Switch restores remote power")); Shot(TEXT("Online"),true); }
    if (Step==500) { ParkedAtRelay=Remote.Location(); Pressed.Add(EKeys::R); }
    if (Step==505)
    {
        Expect(!Remote.Active() && Player->GetViewTarget()==Pawn && !Player->IsMoveInputIgnored() &&
            !Player->IsLookInputIgnored() && Remote.Restored(),TEXT("Remote return restores operator input"));
        Control(3);
    }
    if (Step==521) Left();
    if (Step==525)
    {
        Expect(Remote.Active() && Remote.Location().Equals(ParkedAtRelay,.1),TEXT("Remote re-entry at parked location"));
        Expect(!World->LineTraceTestByChannel(Eye,S.Supply->GetActorLocation(),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Pawn)),TEXT("Shutter clears supply after reset"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==528)
    {
        Expect(bOpen && !Remote.Active(),TEXT("Menu safely interrupts link"));
        Pressed.Add(EKeys::BackSpace);
    }
    if (Step==532)
    {
        Expect(!Remote.Restored() && !Remote.Active() && S.Watch.Enabled() && !Scope.Solved() &&
            !Bay.Solved() && !Bay.Open() && !Player->IsMoveInputIgnored(),TEXT("Reset entire loop"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==535) Pressed.Add(EKeys::C);
    if (Step==538)
    {
        Expect(Scope.Solved() && !Bay.Open() && !Bay.Solved(),TEXT("Patch quick start"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==541) Pressed.Add(EKeys::Home);
    if (Step==544)
    {
        Expect(!Bay.Solved() && !Bay.Open() && !Remote.Active(),TEXT("Remote shortcut leaves the cabinet untouched"));
        Place({158,2470,100},-90);
        Player->SetControlRotation({-4,-90,0});
    }
    if (Step==561) Shot(TEXT("Bench"));
    if (Step==564) S.Jump(0,false);
    if (Step==575) Control(0,EControl::Next);
    if (Step==582) Left();
    if (Step==585)
    {
        Expect(S.Video[0].KeyDepth(1)<9.1 && S.Video[0].KeyDepth(0)>10.,
            TEXT("Only the physical NEXT cap moves on click"));
        Shot(TEXT("Next"),true);
    }
    if (Step==592)
    {
        Expect(S.Second && S.DockWatch.Enabled(),TEXT("Switch live camera"));
        Shot(TEXT("DockCamera"));
        Control(0);
    }
    if (Step==599) Left();
    if (Step==603)
    {
        Expect(!S.DockWatch.Enabled() && S.Watch.Enabled(),TEXT("Independent camera isolation"));
        S.Jump(3,true);
        Pressed.Add(EKeys::F2);
    }
    if (Step==606) Control(3,EControl::Dock);
    if (Step==610) Left();
    if (Step==612) Control(3);
    if (Step==620) Left();
    if (Step==625)
    {
        Expect(Remote.Active(),TEXT("Remote during breach"));
        bPeaceful=false;
        bLethal=true;
        Robot.Frame=216;
        Robot.Position=FVector2D(Pawn->GetActorLocation())+FVector2D(0,83);
        Robot.Floor=0;
        Robot.Heading=-UE_DOUBLE_PI/2;
    }
    if (Step==631)
        Expect(HasDied() && !Remote.Active() && Player->GetViewTarget()==Pawn,
            TEXT("Guard catches physical operator during remote control"));
    if (Step==672) Pressed.Add(EKeys::R);
    if (Step==681)
    {
        Expect(!HasDied() && !Remote.Active() && !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored()
            && !Bay.Solved() && S.DockWatch.Enabled(),TEXT("Death restart clears link and input locks"));
        bPeaceful=true;
        Place({125,2330,100},-45);
        Action("bait");
    }
    if (Step==688)
    {
        Expect(Field.bHeld,TEXT("Throwable equipped for camera"));
        if (!Field.bHeld) { FinishTest(); return; }
        // Account for hand offset and the same gravity used by the regular throw preview.
        const double Speed=Field.Throwables[Field.Item].Speed;
        FRotator AimThrow=(S.Watch.Eye()-Eye).Rotation();
        for (int I=0;I<5;++I)
        {
            const FVector Offset=S.Watch.Eye()-Eye-AimThrow.RotateVector({43,10,-12});
            AimThrow=(Offset+FVector(0,0,490*Offset.SizeSquared()/(Speed*Speed))).Rotation();
        }
        Player->SetControlRotation(AimThrow);
    }
    if (Step>=689 && Step<=696) Held.Add(EKeys::RightMouseButton);
    if (Step==694) { Shot(TEXT("Throw")); Left(); }
    if (Step==709) Player->SetControlRotation((MountAtStart-Eye-FVector(0,0,38)).Rotation());
    if (Step==715) Shot(TEXT("Sparks"));
    if (Step==730) Shot(TEXT("Dangling"));
    if (Step==732)
    {
        Expect(S.Watch.Broken() && S.DockWatch.Enabled() && !Field.Busy(),
            TEXT("Real thrown prop breaks only the struck camera"));
        S.Reset();
        Expect(S.Watch.Enabled() && !S.Watch.Broken() && !S.Watch.Dangling() &&
            S.Watch.SparkCount()==0 && S.Watch.BodyCenter().Equals(MountAtStart,.1),TEXT("Repair by station reset"));
        Health=40;
        Pressed.Add(EKeys::F1);
    }
    if (Step==737) Pressed.Add(EKeys::R);
    if (Step==742)
    {
        Expect(!bOpen && Health==100 && !Field.bHeld,TEXT("Restore health is separate from quick equip"));
        S.Jump(2,true);
    }
    if (Step==750) Aim(2,{512,400});
    if (Step==755) Left();
    if (Step==786)
    {
        Expect(Bay.Open(),TEXT("Mouse opens latch from cabinet shortcut"));
        const FVector Behind=S.Panels[3].WorldPoint(S.Video[1].Target(EControl::Lever),S.Video[1].Depth(EControl::Lever));
        FHitResult Hit;
        World->LineTraceSingleByChannel(Hit,{215,2140,164},Behind,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn));
        Expect(Hit.bBlockingHit && FMath::Abs(Hit.ImpactPoint.X-254.8)<2.,TEXT("Open leaf shields the adjacent lever"));
    }
    Connect(Step-787,0,Bay.Destination(0));
    if (Step==807)
    {
        Expect(Bay.Connected()==1 && !Bay.Solved(),TEXT("Single plug leaves the cabinet incomplete"));
        Right();
    }
    if (Step==812)
    {
        Expect(Bay.Connected()==0 && !Bay.Holding(),TEXT("Right click withdraws the selected plug"));
        S.Reset();
        Place({50,2177,99},-68);
    }
    if (Step==821) Aim(1,Scope.Target(1),Scope.DialDepth());
    if (Step==832) { Shot(TEXT("Oblique"),true); Scroll(false); }
    if (Step==837)
    {
        Expect(Scope.Value(1)==3 && Scope.Value(0)==2 && Scope.Value(2)==3,TEXT("Parallax on the protruding dial"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==841) Scroll(true);
    if (Step==846)
    {
        Expect(bOpen && Scope.Value(1)==3,TEXT("F1 consumes wheel without changing an instrument"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==852)
    {
        S.Reset();
        Place({160,2450,99},-90);
        Player->SetControlRotation({-4,-90,0});
    }
    if (Step==869) Shot(TEXT("ColdBench"));
    if (Step==877) S.Jump(2,true);
    if (Step==882) Aim(2,{512,400});
    if (Step==887) Left();
    Connect(Step-915,1,Bay.Destination(1));
    if (Step==934) Aim(2,Bay.Socket(false,0),Bay.SocketDepth());
    if (Step==938) Left();
    if (Step==941)
    {
        Expect(Bay.Holding() && Bay.Connected()==1,TEXT("Loose lead beside a patched lead"));
    }
    if (Step==946) Expect(!Bay.Holding() && Bay.Closing(),TEXT("Closing releases the loose plug"));
    if (Step==972)
    {
        Expect(Bay.Closed() && Bay.Connected()==1,TEXT("Shut cabinet retains wiring"));
        S.Jump(3,true);
        Expect(!Bay.Open() && Bay.Link(1)==Bay.Destination(1) && Bay.Connected()==1,
            TEXT("Teleoperation shortcut cannot change a partial solution"));
        S.Jump(2,true);
    }
    if (Step==974) Aim(2,{512,400});
    if (Step==976) Left();
    if (Step==1002)
    {
        Expect(Bay.Open() && Bay.Link(1)==Bay.Destination(1),TEXT("Reopen preserves earlier connection"));
        Bay.PrepareTest();
        Aim(2,Bay.ClosePoint(),Bay.CloseDepth());
    }
    if (Step==1010) { Shot(TEXT("Pull"),true); Left(); }
    if (Step==1040)
    {
        Expect(Bay.Closed() && Bay.Solved(),TEXT("Pull handle closes energized cabinet"));
        Left();
    }
    if (Step==1070)
    {
        Expect(Bay.Open() && Bay.Solved(),TEXT("Reopen after final connection"));
        S.Jump(3,true);
    }
    if (Step==1077) Control(3,EControl::Bench);
    if (Step==1082) Left();
    if (Step==1086) Control(3);
    if (Step==1091) Shot(TEXT("Selector"),true);
    if (Step==1093) Pressed.Add(EKeys::E);
    static FVector2D BeforeDrive,ReleasePoint;
    static double ReleaseFloor,ReleaseHeading;
    if (Step==1097)
    {
        Expect(Remote.Active() && Remote.TypeA() && Robot.Controlled() && Remote.HasOptics() &&
            Player->GetViewTarget()==Remote.View(),TEXT("Type A takes the live camera and suspends the AI"));
        BeforeDrive=Robot.Position;
        Robot.HearImpact(Pawn->GetActorLocation());
    }
    if (Step>=1100 && Step<1130) Held.Add(EKeys::W);
    if (Step==1126)
    {
        if (FApp::CanEverRender()) Expect(Remote.HasExitHint(),TEXT("Type A view shows the exit key"));
        Shot(TEXT("TypeA"),true);
        Expect(!Remote.Detects(TEXT("RELAY")),TEXT("Guard cannot see the relay through the duct"));
    }
    if (Step==1134)
    {
        Expect((Robot.Position-BeforeDrive).Size()>10 && !Robot.bCaught && !Robot.bInvestigating &&
               FVector::Distance(Remote.View()->GetActorLocation(),Robot.SensorTransform().GetLocation())<1.,
               TEXT("Existing Type A rig moves with operator input"));
        ReleasePoint=Robot.Position;
        ReleaseFloor=Robot.Floor;
        ReleaseHeading=Robot.Heading;
    }
    if (Step==1135)
        Expect(!Remote.Active() && !Remote.HasExitHint() && Remote.Markers()==0 && !Robot.Controlled() && !Player->IsMoveInputIgnored() &&
               Player->GetViewTarget()==Pawn && (Robot.Position-ReleasePoint).Size()<.1 &&
               FMath::IsNearlyEqual(Robot.Floor,ReleaseFloor) && FMath::IsNearlyEqual(Robot.Heading,ReleaseHeading) &&
               !Robot.Last.IsSet() && !Robot.bInvestigating && Robot.Vigilance==0 &&
               FString(RetroFilterName())==TEXT("PS1 Balanced 432p"),TEXT("AI returns at the handoff position with player lens intact"));
    if (Step==1198)
    {
        Expect((Robot.Position-ReleasePoint).Size()>5,TEXT("Patrol proceeds under AI control"));
        Control(3);
    }
    if (Step==1205) Left();
    static FRotator GuardAim;
    if (Step==1206)
    {
        GuardAim=Remote.View()->GetActorRotation();
        Remote.Look(100,20);
    }
    if (Step==1209)
    {
        const auto Turn=(Remote.View()->GetActorRotation()-GuardAim).GetNormalized();
        Expect(FMath::IsNearlyEqual(Turn.Yaw,56.,.1) && FMath::IsNearlyEqual(Turn.Pitch,11.2,.1),
               TEXT("Guard sensor uses the same amplified look response"));
        Expect(Robot.Controlled(),TEXT("Reacquire Type A"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==1213)
    {
        Expect(!Robot.Controlled() && !Remote.Active() && bOpen && Player->GetViewTarget()==Pawn,TEXT("F1 returns control to AI"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==1218)
    {
        Expect(!Player->IsLookInputIgnored() && !Player->IsMoveInputIgnored(),TEXT("Closing F1 restores human controls"));
        Control(3);
    }
    if (Step==1224) Left();
    if (Step==1228) Pressed.Add(EKeys::F2);
    if (Step==1235)
    {
        Expect(!Remote.Active() && !Robot.Controlled() && Robot.Frame<216,TEXT("Breach reset safely breaks manual control"));
    }
    // Spawn individual, independently authored modules facing the other way.
    // These are normal editor classes. No part of the default bench is reused.
    static TWeakObjectPtr<AFactoryStation> Extra[4];
    if (Step==1237)
    {
        S.Reset();
        for (int I=0;I<4;++I)
        {
            FTransform Frame(FRotator(0,90,0),FVector(350.-122.*I,2425,0));
            auto* Unit=World->SpawnActorDeferred<AFactoryStation>(AFactoryStation::StaticClass(),Frame);
            Unit->Kind=static_cast<EFactoryStation>(I);
            if (I>=2) Unit->Source=Extra[I-1].Get();
            // Run across the clear aisle, away from the vault rail and the first duct.
            Unit->Dock={-178,-446,0};
            Unit->Relay={-178,-194,0};
            Unit->FinishSpawning(Frame);
            Extra[I]=Unit;
        }
    }
    if (Step<1241) return;
    if (Step==1241)
    {
        bool Installed=true;
        for (int I=0;I<4;++I) Installed &= Extra[I].IsValid() && Extra[I]->System() && Extra[I]->System()->Panels[I].Glass;
        Expect(Installed,TEXT("Four independent native station actors register at runtime"));
        if (!Installed) { FinishTest(); return; }
    }
    const auto Screen=Extra[0]->System(),Osc=Extra[1].IsValid()?Extra[1]->System():nullptr,Box=Extra[2]->System(),Desk=Extra[3]->System();
    auto AimUnit=[&](int Unit,FVector2D Pixel,double Depth){
        Player->SetControlRotation((Extra[Unit]->System()->Panels[Unit].WorldPoint(Pixel,Depth)-Eye).Rotation());
    };
    auto AtSwitch=[&](int Unit,EControl Key)
    {
        auto& Video=Extra[Unit]->System()->Video[Unit/3];
        AimUnit(Unit,Video.Target(Key),Video.Depth(Key));
    };
    if (Step==1241) Screen->Jump(0,false);
    if (Step==1248) AtSwitch(0,EControl::Next);
    if (Step==1255) Left();
    if (Step==1260)
    {
        Expect(Screen->Second && !S.Second && (!FApp::CanEverRender() || Screen->DockWatch.Feed()),
            TEXT("Rotated surveillance unit has independent channel and live video"));
        AtSwitch(0,EControl::Lever);
    }
    if (Step==1266) Left();
    if (Step==1270)
    {
        Expect(!Screen->DockWatch.Enabled() && S.DockWatch.Enabled(),TEXT("Local isolation only affects its own camera"));
        Box->Jump(2,false);
    }
    if (Step==1278) AimUnit(2,{512,400},0);
    if (Step==1285) Left();
    if (Step==1290)
    {
        Expect(Box->Patch.Closed(),TEXT("Linked cabinet waits for its own signal"));
        Osc->Jump(1,false);
    }
    for (int I=0;I<3;++I)
    {
        const int T=Step-1297-I*14;
        if (!T) AimUnit(1,Osc->Scope.Target(I),Osc->Scope.DialDepth());
        if (T==6 || T==9) Scroll(I!=1);
    }
    if (Step==1344)
    {
        Expect(Osc->Scope.Solved() && Extra[1]->Output && !Scope.Solved(),TEXT("Rotated dials fire independent output"));
        Shot(TEXT("SecondScope"));
        Box->Jump(2,false);
    }
    if (Step==1350) AimUnit(2,{512,400},0);
    if (Step==1355) Left();
    if (Step==1385)
    {
        Expect(Box->Patch.Open() && !Bay.Open(),TEXT("Rotated doors open on the wired interlock"));
        Shot(TEXT("SecondBox"));
    }
    for (int I=0;I<3;++I)
    {
        const int T=Step-1388-I*19;
        if (T==0 || T==9) AimUnit(2,Box->Patch.Socket(T==9,T==0?I:Box->Patch.Destination(I)),Box->Patch.SocketDepth());
        if (T==6 || T==15) Pressed.Add(EKeys::E);
    }
    if (Step==1449)
    {
        Expect(Extra[2]->Output && Box->Patch.Solved() && !Bay.Solved(),TEXT("Independent physical wiring feeds remote station"));
        Desk->Jump(3,false);
    }
    static FVector DockAtStart,ReleaseAt;
    if (Step==1457)
    {
        DockAtStart=Desk->Remote.Location();
        AtSwitch(3,EControl::Dock);
    }
    if (Step==1463) Left();
    if (Step==1467) AtSwitch(3,EControl::Lever);
    if (Step==1474) Left();
    if (Step==1480)
    {
        Expect(Extra[3]->Driving && !Desk->Remote.TypeA() && !Remote.Active(),TEXT("Rotated teleoperation has a separate crawler"));
        Shot(TEXT("SecondR04"),true);
    }
    if (Step>=1480 && Step<1536) Held.Add(EKeys::W);
    if (Step==1538) Pressed.Add(EKeys::E);
    if (Step==1544)
    {
        Expect(Extra[3]->Output && !Remote.Restored() && FVector::Dist2D(DockAtStart,Desk->Remote.Location())>130.,
            TEXT("Rotated crawler reaches local relay without workshop coordinates"));
        ReleaseAt=Desk->Remote.Location();
        Pressed.Add(EKeys::R);
    }
    if (Step==1548)
    {
        Expect(!Stations.Driving() && !Player->IsLookInputIgnored() && Desk->Remote.Location().Equals(ReleaseAt,.1),
            TEXT("Crawler parks at handoff"));
        Extra[1]->ResetStation();
    }
    if (Step==1554)
    {
        Expect(!Extra[2]->Output && !Extra[3]->Output && Box->Patch.Solved(),TEXT("Source reset drops output and preserves plugs"));
        Extra[2]->SetSource(nullptr);
    }
    if (Step==1559)
    {
        Expect(Extra[2]->Output,TEXT("Unlinked cabinet can operate alone"));
        AtSwitch(3,EControl::Bench);
    }
    if (Step==1566) Left();
    if (Step==1570) AtSwitch(3,EControl::Lever);
    if (Step==1577) Left();
    if (Step==1583)
    {
        Expect(Extra[3]->Driving && Robot.Controlled(),TEXT("Placed teleoperation can take over the real AI unit"));
        Extra[2]->SetEnabled(false);
    }
    if (Step==1589)
    {
        Expect(!Robot.Controlled() && !Stations.Driving() && Player->GetViewTarget()==Pawn,
            TEXT("Source power loss returns control to AI"));
        Extra[0]->SetEnabled(false);
        Extra[2]->SetEnabled(true);
        Extra[2]->SetSource(Extra[1].Get());
        Extra[1]->Destroy();
    }
    if (Step==1594)
    {
        Expect(!Screen->Watch.Enabled() && !Screen->Watch.Feed() && !Extra[0]->Alert,TEXT("Unpowered CCTV stops capturing"));
        Expect(!Extra[2]->Output,TEXT("Removing an upstream station fails closed"));
    }
    if (Step==1608)
        Expect(!Desk->Remote.Active() && Desk->Remote.Location().Equals(ReleaseAt,.1),
            TEXT("R04 stays parked during a power loss"));
    if (Step==1611) Place({-77,2156,99},-53);
    if (Step==1620) Aim(0,{512,400});
    if (Step==1630) { Shot(TEXT("CRT-Side")); Control(0,EControl::Next); }
    if (Step==1638) Pressed.Add(EKeys::E);
    if (Step==1643)
    {
        Expect(S.Second && S.DockWatch.Enabled(),TEXT("Oblique NEXT picks the projecting keybed"));
        Shot(TEXT("Keyboard"),true);
    }
    if (Step==1652) Left();
    if (Step==1666)
        Expect(!S.Second && S.Video[0].KeyDepth(1)>10.,TEXT("NEXT wraps back to the bench and releases"));
    if (Step==1670)
        Aim(0,S.Video[0].Target(EControl::Next)+FVector2D(0,43),S.Video[0].Depth(EControl::Next));
    if (Step==1676) Left();
    if (Step==1684)
        Expect(S.Second && S.DockWatch.Enabled(),TEXT("Lower lip of NEXT key responds below the glass"));
    if (Step==1720)
    {
        Expect(!Desk->Remote.Active() && Desk->Remote.Restored() && Desk->Remote.Location().Equals(ReleaseAt,.1),
            TEXT("R04 remains at the last driven position with the relay latched"));
        Extra[3]->ResetStation();
        Expect(Desk->Remote.Location().Equals(DockAtStart,.1),TEXT("Explicit reset returns R04 to its own dock"));
        const TWeakObjectPtr<AActor> OldPanel=Box->Panels[2].Glass;
        for (auto& Unit:Extra) if (Unit.IsValid()) Unit->Destroy();
        Expect(!OldPanel.IsValid(),TEXT("Removing a placed station cleans up its own fixtures"));
        FinishTest();
    }
}
#endif
