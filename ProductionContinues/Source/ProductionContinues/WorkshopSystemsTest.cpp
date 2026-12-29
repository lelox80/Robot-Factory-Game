#include "Workshop.h"
#include "Camera/CameraActor.h"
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
    auto Aim=[&](int Unit,FVector2D Pixel){
        Player->SetControlRotation((S.Panels[Unit].WorldPoint(Pixel)-Eye).Rotation());
    };
    auto Left=[&](){ Pressed.Add(EKeys::LeftMouseButton); };
    auto Right=[&](){ Pressed.Add(EKeys::RightMouseButton); };
    auto Connect=[&](int J,int Slot,int Dest){
        if (J==0) Aim(2,Bay.Socket(false,Slot));
        if (J==6) Left();
        if (J==9) Aim(2,Bay.Socket(true,Dest));
        if (J==15) Left();
    };
    if (Step==5)
    {
        bPeaceful=true;
        Expect(S.Ready() && S.Watch.Enabled() && !Scope.Solved() && !Bay.Solved() &&
            !Remote.Active(),TEXT("Systems cold start"));
        Expect(FString(RetroFilterName())==TEXT("PS1 Balanced 432p"),TEXT("Balanced by default"));
        TSet<FKey> Keys;
        for (const auto& Row:Rows) Keys.Add(Row.Key);
        Expect(Keys.Num()==Rows.Num(),TEXT("Unique F1 shortcuts across all Workshop groups"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==9) Pressed.Add(EKeys::Insert);
    if (Step==25) Aim(0,{512,695});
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
    if (Step==106) Aim(3,{512,692});
    if (Step==114) Left();
    if (Step==117)
    {
        Expect(!Remote.Active(),TEXT("Remote interlock"));
        S.Jump(2,false);
    }
    if (Step==125) Aim(2,Bay.Socket(false,0));
    if (Step==131) Left();
    if (Step==134)
    {
        Expect(!Bay.Holding() && Bay.Connected()==0,TEXT("Patch interlock"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==137) Pressed.Add(EKeys::Delete);
    if (Step==147) Aim(1,Scope.Target(0));
    if (Step==156) Shot(TEXT("Signal"));
    if (Step==159 || Step==162 || Step==185 || Step==188) Left();
    if (Step==167) Aim(1,Scope.Target(1));
    if (Step==174 || Step==177) Right();
    if (Step==179) Aim(1,Scope.Target(2));
    if (Step==196)
    {
        Expect(Scope.Solved() && !Bay.Solved(),TEXT("Three dials lock without bypassing the cabinet"));
        Shot(TEXT("Locked"));
    }
    if (Step==198) S.Jump(2,false);
    if (Step==208) Shot(TEXT("Patch"));
    Connect(Step-210,0,0);
    if (Step==228) { Expect(Bay.Failed() && Bay.Connected()==0,TEXT("Wrong cable rejected")); Shot(TEXT("Fault")); }
    if (Step==230) Aim(2,Bay.Socket(false,1));
    if (Step==236) Left();
    if (Step==238) { Expect(Bay.Holding(),TEXT("Grab cable")); Right(); }
    if (Step==240) Expect(!Bay.Holding(),TEXT("Cancel lead with right click"));
    for (int I=0;I<3;++I) Connect(Step-242-20*I,I,Bay.Destination(I));
    if (Step==264) Shot(TEXT("Routing"));
    if (Step==304)
    {
        Expect(Bay.Solved(),TEXT("All three leads energize the remote station"));
        Shot(TEXT("Powered"));
    }
    if (Step==309) S.Jump(3,false);
    if (Step==318) Aim(3,{512,688});
    if (Step==328)
    {
        Expect(World->LineTraceTestByChannel(Eye,S.Supply->GetActorLocation(),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Pawn)),TEXT("Supply locker closed before reset"));
        Shot(TEXT("Link"));
    }
    if (Step==330) Left();
    if (Step==336)
    {
        Expect(Remote.Active() && Player->GetViewTarget()==Remote.View() && Player->IsMoveInputIgnored() &&
            Player->GetPawn()==Pawn,TEXT("Remote view retains operator possession"));
        Shot(TEXT("Crawler"),true);
        Pressed.Add(EKeys::E);
    }
    if (Step==340) Expect(!Remote.Restored(),TEXT("Relay out of reach"));
    if (Step>340 && Step<440) Held.Add(EKeys::W);
    if (Step==389) Shot(TEXT("Duct"),true);
    if (Step==435) Shot(TEXT("Relay"),true);
    if (Step==440)
    {
        Expect(Remote.Active() && FVector::Dist2D(Remote.Location(),Remote.Objective())<105 &&
            FVector::Dist2D(Remote.Location(),Remote.Objective())>=79 &&
            FVector::Dist2D(Pawn->GetActorLocation(),S.Panels[3].Glass->GetActorLocation())<115,
            TEXT("Crawler traverses intake while human remains at desk"));
        Pressed.Add(EKeys::E);
    }
    if (Step==446) { Expect(Remote.Restored(),TEXT("Switch restores remote power")); Shot(TEXT("Online"),true); }
    if (Step==448) Pressed.Add(EKeys::R);
    if (Step==453)
    {
        Expect(!Remote.Active() && Player->GetViewTarget()==Pawn && !Player->IsMoveInputIgnored() &&
            !Player->IsLookInputIgnored() && Remote.Restored(),TEXT("Remote return restores operator input"));
        Aim(3,{512,690});
    }
    if (Step==469) Left();
    if (Step==473)
    {
        Expect(Remote.Active(),TEXT("Remote re-entry"));
        Expect(!World->LineTraceTestByChannel(Eye,S.Supply->GetActorLocation(),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Pawn)),TEXT("Shutter clears supply after reset"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==476)
    {
        Expect(bOpen && !Remote.Active(),TEXT("Menu safely interrupts link"));
        Pressed.Add(EKeys::BackSpace);
    }
    if (Step==480)
    {
        Expect(!Remote.Restored() && !Remote.Active() && S.Watch.Enabled() && !Scope.Solved() &&
            !Bay.Solved() && !Player->IsMoveInputIgnored(),TEXT("Reset entire loop"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==483) Pressed.Add(EKeys::C);
    if (Step==486)
    {
        Expect(Scope.Solved() && !Bay.Solved(),TEXT("Patch quick start"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==489) Pressed.Add(EKeys::Home);
    if (Step==492)
    {
        Expect(Bay.Solved() && !Remote.Active(),TEXT("Remote quick start"));
        Place({158,2470,100},-90);
        Player->SetControlRotation({-4,-90,0});
    }
    if (Step==509) Shot(TEXT("Bench"));
    if (Step==512) S.Jump(0,false);
    if (Step==523) Aim(0,{853,520});
    if (Step==530) Left();
    if (Step==540)
    {
        Expect(S.Second && S.DockWatch.Enabled(),TEXT("Switch live camera"));
        Shot(TEXT("DockCamera"));
        Aim(0,{512,690});
    }
    if (Step==547) Left();
    if (Step==551)
    {
        Expect(!S.DockWatch.Enabled() && S.Watch.Enabled(),TEXT("Independent camera isolation"));
        S.Jump(3,true);
        Pressed.Add(EKeys::F2);
    }
    if (Step==560) Aim(3,{512,687});
    if (Step==568) Left();
    if (Step==573)
    {
        Expect(Remote.Active(),TEXT("Remote during breach"));
        bPeaceful=false;
        bLethal=true;
        Robot.Frame=216;
        Robot.Position=FVector2D(Pawn->GetActorLocation())+FVector2D(0,83);
        Robot.Floor=0;
        Robot.Heading=-UE_DOUBLE_PI/2;
    }
    if (Step==579)
        Expect(HasDied() && !Remote.Active() && Player->GetViewTarget()==Pawn,
            TEXT("Guard catches physical operator during remote control"));
    if (Step==620) Pressed.Add(EKeys::R);
    if (Step==629)
    {
        Expect(!HasDied() && !Remote.Active() && !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored()
            && !Bay.Solved() && S.DockWatch.Enabled(),TEXT("Death restart clears link and input locks"));
        bPeaceful=true;
        Place({125,2330,100},-45);
        Action("bait");
    }
    if (Step==636)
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
    if (Step>=637 && Step<=644) Held.Add(EKeys::RightMouseButton);
    if (Step==642) { Shot(TEXT("Throw")); Left(); }
    if (Step==680)
    {
        Expect(S.Watch.Broken() && S.DockWatch.Enabled() && !Field.Busy(),
            TEXT("Real thrown prop breaks only the struck camera"));
        S.Reset();
        Expect(S.Watch.Enabled() && !S.Watch.Broken(),TEXT("Repair by station reset"));
        Health=40;
        Pressed.Add(EKeys::F1);
    }
    if (Step==685) Pressed.Add(EKeys::R);
    if (Step==690)
    {
        Expect(!bOpen && Health==100 && !Field.bHeld,TEXT("Restore health is separate from quick equip"));
        FinishTest();
    }
}
#endif
