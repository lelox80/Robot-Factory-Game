#include "Workshop.h"
#include "Camera/CameraActor.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FWorkshop::TestSystems(int Step)
{
    auto& S=Systems;
    auto& Remote=S.Remote;
    auto& Bay=S.Patch;
    auto& Scope=S.Scope;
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
        bPeaceful=true;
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
        Control(0);
    }
    if (Step==64) { Aim(0,{512,400}); }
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
        S.Watch.Toggle();
        Expect(!S.Watch.Enabled(),TEXT("Power cannot repair the broken lens"));
    }
    if (Step==98) { Shot(TEXT("Damaged")); S.Jump(3,false); }
    if (Step==106) Control(3);
    if (Step==114) Left();
    if (Step==117)
    {
        Expect(!Remote.Active(),TEXT("Remote interlock"));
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
        Expect(Bay.Solved(),TEXT("All three leads energize the remote station"));
        Shot(TEXT("Powered"));
    }
    if (Step==361) S.Jump(3,false);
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
        Expect(Remote.Active() && Player->GetViewTarget()==Remote.View() && Player->IsMoveInputIgnored() &&
            Player->GetPawn()==Pawn,TEXT("Remote view retains operator possession"));
        Shot(TEXT("Crawler"),true);
        Pressed.Add(EKeys::E);
    }
    if (Step==392) Expect(!Remote.Restored(),TEXT("Relay out of reach"));
    if (Step>392 && Step<492) Held.Add(EKeys::W);
    if (Step==441) Shot(TEXT("Duct"),true);
    if (Step==487) Shot(TEXT("Relay"),true);
    if (Step==492)
    {
        Expect(Remote.Active() && FVector::Dist2D(Remote.Location(),Remote.Objective())<105 &&
            FVector::Dist2D(Remote.Location(),Remote.Objective())>=79 &&
            FVector::Dist2D(Pawn->GetActorLocation(),S.Panels[3].Glass->GetActorLocation())<115,
            TEXT("Crawler traverses intake while human remains at desk"));
        Pressed.Add(EKeys::E);
    }
    if (Step==498) { Expect(Remote.Restored(),TEXT("Switch restores remote power")); Shot(TEXT("Online"),true); }
    if (Step==500) Pressed.Add(EKeys::R);
    if (Step==505)
    {
        Expect(!Remote.Active() && Player->GetViewTarget()==Pawn && !Player->IsMoveInputIgnored() &&
            !Player->IsLookInputIgnored() && Remote.Restored(),TEXT("Remote return restores operator input"));
        Control(3);
    }
    if (Step==521) Left();
    if (Step==525)
    {
        Expect(Remote.Active(),TEXT("Remote re-entry"));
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
        Expect(Bay.Solved() && !Remote.Active(),TEXT("Remote quick start"));
        Place({158,2470,100},-90);
        Player->SetControlRotation({-4,-90,0});
    }
    if (Step==561) Shot(TEXT("Bench"));
    if (Step==564) S.Jump(0,false);
    if (Step==575) Control(0,EControl::Dock);
    if (Step==582) Left();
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
    if (Step==732)
    {
        Expect(S.Watch.Broken() && S.DockWatch.Enabled() && !Field.Busy(),
            TEXT("Real thrown prop breaks only the struck camera"));
        S.Reset();
        Expect(S.Watch.Enabled() && !S.Watch.Broken(),TEXT("Repair by station reset"));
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
        Expect(Bay.Connected()==1 && !Bay.Solved(),TEXT("Single plug cannot power the robot"));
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
    if (Step==877)
    {
        FinishTest();
    }
}
#endif
