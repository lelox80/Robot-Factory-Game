#include "Arrival.h"
#include "Workshop.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// Run inside the selected map at 45 Hz with -FactorySmokeTest -usefixedtimestep -fps=45.
// Drive gameplay after input sampling so the normal update, collision and rendering paths run.
void FFactoryGame::Expect(bool Passed, const TCHAR *Check)
{
    if (!Passed)
    {
        bTestFailed = true;
        UE_LOG(LogTemp, Error, TEXT("Factory test failed at %d: %s (%s)"), TestStep, Check,
               *Pawn->GetActorLocation().ToString());
    }
    else
        UE_LOG(LogTemp, Display, TEXT("Factory passed: %s"), Check);
}
void FFactoryGame::FinishTest()
{
    UE_LOG(LogTemp, Display, TEXT("Factory test %s"), bTestFailed ? TEXT("FAILED") : TEXT("PASSED"));
    FPlatformMisc::RequestExitWithStatus(false, bTestFailed ? 1 : 0);
}
// Exercise the real F1 actions while each scenario already has the menu open.
void FFactoryGame::TestRetroControls(int Step)
{
    const bool Attached = RetroFX.IsValid() && Camera->PostProcessSettings.WeightedBlendables.Array.ContainsByPredicate(
        [this](const FWeightedBlendable &Entry) { return Entry.Object == RetroFX.Get() && Entry.Weight == 1; });
    switch (Step)
    {
    case 0:
        Expect(bOpen && Attached && RetroFilter == 4, TEXT("PS1 Balanced is the startup filter"));
        Pressed.Add(EKeys::F);
        break;
    case 1:
        Expect(Attached && RetroFilter == 5 && Rows[Selected].Action == "retro", TEXT("F selects Grit"));
        Pressed.Add(EKeys::Enter);
        break;
    case 2:
        Expect(Attached && RetroFilter == 2, TEXT("Enter selects 288p"));
        Pressed.Add(EKeys::SpaceBar);
        break;
    case 3:
        Expect(Attached && RetroFilter == 6, TEXT("Space selects Raw"));
        Pressed.Add(EKeys::End);
        break;
    case 4:
        Expect(!Attached && RetroFilter == 0 && Lens == 2 && bOpen, TEXT("End removes only retro filter"));
        break;
    }
}

// Standalone -RetroShots, with rendering enabled. Wait for the first exposure to settle.
void FFactoryGame::RetroShots(int Step)
{
    auto Shot = [](const TCHAR *Name, bool WithUI = false) {
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Retro-")) + Name, WithUI, false);
    };
    switch (Step)
    {
    case 1:
        Expect(FApp::CanEverRender() && RetroFilter == 4, TEXT("retro capture starts with Balanced"));
        if (bTestFailed) FinishTest();
        break;
    case 105: Shot(TEXT("4")); break;
    case 108:
        Selected = Rows.IndexOfByPredicate([](const Factory::FMenuRow &Row) { return Row.Action == "retro"; });
        Expect(Selected != INDEX_NONE, TEXT("graphics menu includes retro filter"));
        if (bTestFailed) FinishTest();
        break;
    case 110: case 121: case 135: case 139: case 153: case 157: case 171: case 177:
        Pressed.Add(EKeys::F1);
        break;
    case 113:
        Expect(bOpen && RetroFX.IsValid() && RetroFilter == 4, TEXT("opening F1 keeps Balanced"));
        Shot(TEXT("Balanced"), true);
        break;
    case 115: Pressed.Add(EKeys::F); break;
    case 118: Shot(TEXT("Menu"), true); break;
    case 130:
        Expect(RetroFilter == 5 && !bOpen, TEXT("Grit after closing menu"));
        Shot(TEXT("5"));
        break;
    case 137: Pressed.Add(EKeys::Enter); break;
    case 148:
        Expect(RetroFilter == 2 && !bOpen, TEXT("288p after closing menu"));
        Shot(TEXT("2"));
        break;
    case 155: Pressed.Add(EKeys::SpaceBar); break;
    case 166:
        Expect(RetroFilter == 6 && !bOpen, TEXT("Raw after closing menu"));
        Shot(TEXT("6"));
        break;
    case 173: Pressed.Add(EKeys::Down); break;
    case 175:
        Expect(Rows[Selected].Action == "retroOff", TEXT("arrow selects reset"));
        Pressed.Add(EKeys::Enter);
        break;
    case 186:
        Expect(RetroFilter == 0 && !bOpen && Lens == 2 && !Player->IsLookInputIgnored(),
               TEXT("reset restores original view and input"));
        Shot(TEXT("Reset"));
        break;
    case 195:
        if (!bArrival) FinishTest();
        else Player->SetControlRotation({28,149,0});
        break;
    case 248: Shot(TEXT("Birches")); break;
    case 255:
    {
        bool Found = false;
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            const auto Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
            if (!Mesh || Mesh->GetPathName() != TEXT("/Game/Arrival/Works/Car.Car")) continue;
            const auto Pose = It->GetActorTransform();
            const auto At = Pose.TransformPosition(FVector(402,320,100));
            const auto Aim = (Pose.TransformPosition(FVector(0,0,85)) - (At + FVector(0,0,66))).Rotation();
            Place(At,Aim.Yaw);
            Player->SetControlRotation(Aim);
            Found = true;
            break;
        }
        Expect(Found, TEXT("arrival estate present"));
        break;
    }
    case 310: Shot(TEXT("Estate")); break;
    case 320: FinishTest(); break;
    }
}
void FArrival::TestFrame(int Step)
{
    if (Step >= 61 && Step <= 65) TestRetroControls(Step - 61);
    if (Step == 2 || Step == 5) Pressed.Add(EKeys::L);
    if (Step == 4) Expect(MenuValue("torch") == TEXT("On"), TEXT("arrival light on"));
    if (Step == 7) Expect(MenuValue("torch") == TEXT("Off"), TEXT("arrival light off"));
    if (Step == 11 && FApp::CanEverRender())
        Expect(MenuWidget.IsValid() && Player->bShowMouseCursor && Player->IsLookInputIgnored(),
               TEXT("menu owns pointer"));
    if (Step == 12 && FApp::CanEverRender())
    {
        TestMenuClick(5, true);
        Expect(Rows[Selected].Action == "fast" && !bFast, TEXT("click category without triggering action"));
    }
    if (Step == 13 && FApp::CanEverRender()) TestMenuClick(5);
    if (Step == 14 && FApp::CanEverRender())
    {
        Expect(bFast && bOpen, TEXT("mouse toggle"));
        TestMenuClick(5);
    }
    if (Step == 16 && FApp::CanEverRender())
        Expect(!bFast && !bOpen && !Player->bShowMouseCursor && !Player->IsLookInputIgnored(),
               TEXT("menu restores camera"));
    if (Step == 80 && FApp::CanEverRender())
        Pressed.Add(EKeys::F1);
    if (Step == 90 && FApp::CanEverRender())
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(TEXT("DebugMouse"), true, false);
    }
    if (Step == 95 && FApp::CanEverRender()) TestMenuClick(INDEX_NONE);
    if (Step == 96 && FApp::CanEverRender())
        Expect(!bOpen && !bMenuInput && !Player->IsMoveInputIgnored(), TEXT("click close"));
    if (FParse::Param(FCommandLine::Get(), TEXT("FactoryShots")) &&
        (Step == 550 || Step == 1500 || Step == 1760 || Step == 1865 || Step == 1970 || Step == 2040))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Vitals%d"), Step), true, false);
    if (Step == 10 || Step == 60 || Step == 300 || Step == 480)
        Pressed.Add(EKeys::F1);
    if (Step == 15)
        Pressed.Add(EKeys::Four);
    if (Step == 25 || Step == 50 || Step == 75 || Step == 320 || Step == 340 || Step == 420 || Step == 520 ||
        Step == 680)
        Pressed.Add(EKeys::E);
    if (Step == 55)
        Expect(bPower && bBox, TEXT("power restored"));
    if (Step == 65)
        Pressed.Add(EKeys::Two);
    if (Step == 299)
        Expect(Phase == EGate::Open, TEXT("intercom and gate"));
    if (Step == 305)
        Pressed.Add(EKeys::Nine);
    if (Step == 330)
        Place({1820, 46, 100}, 0);
    if (Step == 410)
    {
        Expect(Carts[0].Progress == 1 && Carts[1].Progress == 1, TEXT("both trolleys moved"));
        Place({1970, 0, 100}, 0);
    }
    if (Step == 479)
    {
        Expect(Door == 1, TEXT("staff door"));
        Place({3160, 0, 100}, 0);
    }
    if (Step == 485)
    {
        Expect(bReleased, TEXT("ladder unlocked"));
        Pressed.Add(EKeys::F4);
    }
    if (Step == 530)
    {
        Expect(Field.bHeld, TEXT("stone picked up"));
        Place({1390, -1200, 100}, -1.4);
        Player->SetControlRotation({21.7, -1.4, 0});
    }
    if (Step >= 540 && Step <= 555)
        Held.Add(EKeys::RightMouseButton);
    if (Step == 555)
    {
        Expect(Field.Visible > 1, TEXT("trajectory preview"));
        for (int i = 1; i < Field.Visible; ++i)
        {
            auto *A = Part(Factory::Indexed(TEXT("Arc"), i - 1));
            auto *B = Part(Factory::Indexed(TEXT("Arc"), i));
            if (!A->GetActorTransform().TransformPosition({50, 0, 0}).Equals(
                B->GetActorTransform().TransformPosition({-50, 0, 0}), .2))
                Expect(false, TEXT("trajectory joint"));
        }
        Pressed.Add(EKeys::LeftMouseButton);
    }
    if (Step == 660)
    {
        Expect(bDown, TEXT("stone hit and lowered ladder"));
        Place({1640, -1200, 101}, 0);
    }
    if (Step == 855)
    {
        Expect(!bLocked && Pawn->GetActorLocation().Z > 480, TEXT("climb and restore input"));
        Place({3180, -1940, 844}, 0);
    }
    if (Step == 1360)
        Expect(bFailed, TEXT("missed rescue"));
    if (Step == 1410)
        Expect(bLocked && !bFailed && Clock < 7, TEXT("belt retry"));
    if (Step > 1410 && Rescue.Remaining >= 0)
        Pressed.Add(EKeys::SpaceBar);
    if (Step == 1510)
        Expect(bActive, TEXT("belt active"));
    if (Step == 1750)
    {
        Expect(bEscaped && !bLocked && Pawn->GetActorEnableCollision(), TEXT("roll off belt"));
        Expect(Health == 12 && Wound > .5 && NextBeat > Time - .1, TEXT("injury survives retry"));
        Place({4090, -2380, -482}, -90);
        Player->SetControlRotation({-25, -90, 0});
    }
    if (Step == 1765)
        Pressed.Add(EKeys::E);
    if (Step == 1800)
    {
        Expect(Health == 100 && Part("FirstAid")->IsHidden() && Wound == 0, TEXT("first aid"));
        Action("reset");
        Expect(!bActive && !bReleased && !bPower && !Player->IsMoveInputIgnored(), TEXT("arrival reset"));
        Expect(!Part("FirstAid")->IsHidden(), TEXT("kit reset"));
        Action("throw");
        Place({1510, -821, 100}, 0);
        Player->SetControlRotation({-30, 0, 0});
    }
    if (Step == 1820)
        Pressed.Add(EKeys::E);
    if (Step == 1830)
    {
        Expect(Field.bHeld && Field.Item >= 0 && Field.Throwables[Field.Item].Name == "Prop0", TEXT("enamel cup pickup"));
        Player->SetControlRotation({12, -20, 0});
    }
    if (Step >= 1835 && Step <= 1870)
        Held.Add(EKeys::RightMouseButton);
    if (Step == 1870)
        Pressed.Add(EKeys::LeftMouseButton);
    if (Step == 1871)
        Expect(!Field.Flight.IsEmpty() && Field.Visible == 0 && !Field.bHeld, TEXT("cup thrown"));
    if (Step == 1930)
    {
        Action("reset");
        Expect(Meter.IsValid() && Recovering.IsValid() && WantsSprint.IsValid(), TEXT("sprint bindings"));
        Expect(Fatigue == 0, TEXT("no blur before exhaustion"));
        Pressed.Add(EKeys::F1);
    }
    if (Step == 1931)
    {
        if (FApp::CanEverRender())
        {
            TestMenuClick(Rows.Num() - 3, true);
        }
        else Pressed.Add(EKeys::K);
    }
    if (Step == 1933 && FApp::CanEverRender()) TestMenuClick(Rows.Num() - 1);
    if (Step == 1980)
    {
        Expect(bExhausted && Fatigue > .9 && NextBreath > Time, TEXT("exhaustion feedback"));
        Action("reset");
        if (Meter.IsValid())
            Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn), .09);
    }
    if (Step >= 1981 && Step < 2050)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector(1, 0, 0), 1);
    }
    if (Step == 1982)
        Expect(!bExhausted && Fatigue == 0, TEXT("partial stamina stays clear"));
    if (Step == 2045)
        Expect(bExhausted && Movement->MaxWalkSpeed <= 250 && Fatigue > 0, TEXT("sprint depletion"));
    if (Step == 2490)
    {
        Expect(!bExhausted && Fatigue == 0, TEXT("sprint recovery"));
        for (FName Anchor : {FName("ViewStaff"), FName("ViewPress"), FName("ViewAisle")})
        {
            Visit(Anchor);
            Expect(Bindings().Contains(Anchor) && Pawn->GetActorLocation().Equals(Part(Anchor)->GetActorLocation(), 1),
                   TEXT("night study anchor"));
        }
        Action("torch");
        Action("reset");
        Expect(MenuValue("torch") == TEXT("Off") && !bActive && !bPower, TEXT("night study reset"));
        Expect(Worker.Rig.Ready() && Breaths.Num()==4 && SprintCapacity>3.7,TEXT("Workshop worker and stamina"));
        Expect(Hiding.Lockers.Num()==21,TEXT("staff locker doors bound"));
        if (Hiding.Lockers.IsEmpty()) {FinishTest();return;}
        const FVector OldEye=Eye, OldRay=Forward;
        bool AllValid=true;
        for (int32 i=0;i<Hiding.Lockers.Num();++i)
        {
            const auto &Center=Hiding.Lockers[i].Center;
            Eye=Center.TransformPosition({165,0,160});
            Forward=Center.TransformVectorNoScale({-1,0,0});
            AllValid &= Hiding.TargetLocker()==i;
        }
        Eye=OldEye;
        Forward=OldRay;
        Expect(AllValid,TEXT("each staff door independently targetable"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==2493) Pressed.Add(EKeys::F10);
    if (Step==2505)
    {
        Expect(!bOpen && Hiding.TargetLocker()==0,TEXT("F10 staff locker prompt"));
        Pressed.Add(EKeys::L);
    }
    if (Step==2515 || Step==2590 || Step==2660) Pressed.Add(EKeys::E);
    if (Step==2546) Expect(Hiding.Transition>0 && !Pawn->GetActorEnableCollision(),TEXT("door entry transition"));
    if (Step==2579)
    {
        Expect(Hiding.bHidden && Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored(),TEXT("hidden with free look"));
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Step==2585) Expect(Hiding.bHidden && !Movement->IsFalling() && !bReleased,TEXT("hiding blocks jump and ladder trigger"));
    if (Step==2655)
        Expect(!Hiding.bHidden && Hiding.Transition<0 && Pawn->GetActorEnableCollision() &&
               !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored(),TEXT("staff locker exit and controls"));
    if (Step==2724)
    {
        Expect(Hiding.bHidden,TEXT("repeat locker entry"));
        Action("reset");
        Expect(!Hiding.bHidden && Pawn->GetActorEnableCollision() && !Player->IsMoveInputIgnored() &&
               Pawn->GetActorLocation().X < -1300,TEXT("reset from locker to car"));
        Pressed.Add(EKeys::V);
    }
    if (Step==2740) Pressed.Add(EKeys::SpaceBar);
    if (Step==2759) Expect(Worker.Rig.Third && Movement->IsFalling() && Pawn->GetActorLocation().Z>166,TEXT("worker jump by gate"));
    if (Step==2790)
    {
        Action("reset");
        Place({-663,-198,101},-90);
    }
    if (Step==2800 || Step==2834 || Step==2840 || Step==2846 || Step==2852) Pressed.Add(EKeys::SpaceBar);
    if (Step==2829) Expect(Worker.Rig.Traverse.Hanging(),TEXT("grip parked car"));
    if (Step==2900)
    {
        Expect(!Worker.Rig.Traverse.Active() && Pawn->GetActorLocation().Z>242,TEXT("pull up on parked car"));
        Action("staff");
        Place({1864,-54,101},0);
    }
    if (Step==2910 || Step==2965) Pressed.Add(EKeys::SpaceBar);
    if (Step==2921) Expect(!Worker.Rig.Traverse.Active() && Door==0,TEXT("cart bypass blocked"));
    if (Step==2958) Place({1510,-843,101},0);
    if (Step==2976) Expect(Worker.Rig.Traverse.Kind==ETraverse::StepUp,TEXT("yard table step up"));
    if (Step==3020)
    {
        Action("reset");
        Expect(!Worker.Rig.Third && !Worker.Rig.Traverse.Active() && !bLocked && !Player->IsMoveInputIgnored(),TEXT("arrival returns to first person"));
        Action("practiceDesk");
    }
    if (Step==3195)
    {
        Expect(Station.Phase=="Wait",TEXT("yard terminal scan"));
        Player->SetControlRotation((Part("Terminal")->GetActorLocation()-FVector(0,0,1)-Eye).Rotation());
    }
    if (Step==3205) Pressed.Add(EKeys::LeftMouseButton);
    if (Step==3209)
    {
        Expect(Station.Phase=="Good",TEXT("yard terminal verdict"));
        Action("practiceTime");
    }
    if (Step==3250) Pressed.Add(EKeys::SpaceBar);
    if (Step==3260)
    {
        Expect(PracticeTime<0 && !Movement->IsFalling(),TEXT("yard reaction without jump"));
        Action("practiceMove");
    }
    if (Step>=3262 && Step<=3300)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector(0,1,0),1.);
    }
    if (Step==3292) Pressed.Add(EKeys::SpaceBar);
    if (Step==3302) Expect(Worker.Rig.Traverse.Kind==ETraverse::Vault,TEXT("practice vault"));
    if (Step==3335)
    {
        Expect(Pawn->GetActorLocation().Y>900,TEXT("vault landing beyond rail"));
        Action("practiceThrow");
    }
    if (Step==3344) Pressed.Add(EKeys::E);
    if (Step==3350)
    {
        Expect(Field.bHeld,TEXT("practice tin pickup"));
        Player->SetControlRotation({8,90,0});
    }
    if (Step>=3352 && Step<=3362) Held.Add(EKeys::RightMouseButton);
    if (Step==3362) Pressed.Add(EKeys::LeftMouseButton);
    if (Step==3390)
        Expect(Part("TestSignal")->GetStaticMeshComponent()->GetMaterial(0)==Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Status")),TEXT("practice throw scoring"));
    if (Step==3400)
    {
        Action("reset");
        Expect(Fixtures.IsEmpty() && !Bindings().Contains("Terminal"),TEXT("remove practice props"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==3403) Pressed.Add(EKeys::G);
    if (Step==3408)
    {
        Expect(!Fixtures.IsEmpty() && !bOpen,TEXT("F1 exercise course"));
        Place({-1715,710,100},90);
        Pressed.Add(EKeys::C);
    }
    if (Step==3425)
    {
        Expect(CurrentGait()==Factory::EGait::Sneak,TEXT("yard sneak"));
        Pressed.Add(EKeys::C);
    }
    if (Step>=3425 && Step<=3448) Held.Add(EKeys::C);
    if (Step>=3450 && Step<=3725) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step==3600) Pressed.Add(EKeys::C);
    if (Step==3610)
        Expect(CurrentGait()==Factory::EGait::Crawl && Pawn->GetActorLocation().Y>845,TEXT("duct prevents standing"));
    if (Step==3730)
    {
        Expect(CurrentGait()==Factory::EGait::Walk && Pawn->GetActorLocation().Y>990,TEXT("stand beyond duct"));
        Place({-2060,740,100},90);
        RestoreVitals();
    }
    if (Step==3740) Pressed.Add(EKeys::SpaceBar);
    if (Step==3800)
        Expect(Worker.Rig.Traverse.Hanging() && Worker.Rig.Traverse.Height>209,TEXT("yard 210 cm grip"));
    if (Step==3995)
        Expect(Worker.Rig.Traverse.Slip>0 && bExhausted && NextBreath>Time,TEXT("yard slip and breath"));
    if (Step==4030)
    {
        Expect(!Worker.Rig.Traverse.Active() && Movement->IsMovingOnGround() &&
               !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored(),TEXT("yard grip failure returns control"));
        Action("inspection");
        Place({3127,-155,100},0);
    }
    if (Step==4170) Place({3127,155,100},0);
    if (Step==4040 || Step==4180)
    {
        Expect(!bReleased && Hiding.TargetLocker()!=INDEX_NONE,TEXT("QC side locker approach"));
        Pressed.Add(EKeys::E);
    }
    if (Step==4100 || Step==4240)
    {
        Expect(Hiding.bHidden && !bReleased,TEXT("QC side locker entered"));
        Pressed.Add(EKeys::E);
    }
    if (Step==4165 || Step==4305)
        Expect(!Hiding.bHidden && !bReleased && !Player->IsMoveInputIgnored(),TEXT("QC side locker exit"));
    if (Step==4310) Place({3160,0,100},0);
    if (Step==4316)
    {
        Expect(bReleased,TEXT("QC approach after hiding unlocks route"));
        Action("reset");
        FinishTest();
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")) &&
        (Step==2509 || Step==2540 || Step==2582 || Step==2734 || Step==2830 || Step==2976 ||
         Step==3199 || Step==3302 || Step==3355 || Step==3391 || Step==3610 || Step==3800))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Player%d"),Step),true,false);
}
void FWorkshop::TestFrame(int Step)
{
    if (Scenario=="Workshop")
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("DiveTest"))) return TestDive(Step);
        if (FParse::Param(FCommandLine::Get(),TEXT("DoorTest"))) return Access.Test(Step);
        if (FParse::Param(FCommandLine::Get(),TEXT("MemoryTest"))) return Memory.Test(Step);
        if (FParse::Param(FCommandLine::Get(),TEXT("DuctTest"))) return Duct.Test(Step);
        if (FParse::Param(FCommandLine::Get(),TEXT("AccessTest"))) return TestAccess(Step);
    }
    if (Scenario=="Workshop" && FParse::Param(FCommandLine::Get(),TEXT("SystemsTest")))
    {
        TestSystems(Step);
        return;
    }
    if (Scenario=="Workshop" && FParse::Param(FCommandLine::Get(),TEXT("TerminalTest")))
    {
        TestTerminal(Step);
        return;
    }
    if (Bindings().Contains("BuilderStart"))
    {
        // The example route is marked in the map, so the builder actors themselves stay reusable.
        if (!Require({"BuilderDoor", "BuilderTop"})) { bTestFailed=true; FinishTest(); return; }
        const FVector Start=Part("BuilderStart")->GetActorLocation();
        const FVector Door=Part("BuilderDoor")->GetActorLocation();
        const FVector Top=Part("BuilderTop")->GetActorLocation();
        const FVector Run=(Door-Start).GetSafeNormal2D();
        const FVector Pos=Pawn->GetActorLocation();
        if (Step==20)
        {
            Expect(Worker.Enabled() && Worker.Rig.Ready() && Movement->IsMovingOnGround(),TEXT("builder walking rig and solid floor"));
            Expect(!bHasRobot && !bHasStation,TEXT("blockout free from scripted encounters"));
        }
        if (Step>=45 && Step<540 && ((Top-Pos)|Run)>0)
            Pawn->AddMovementInput(Run,1);
        if (Step==250) Expect(((Pos-Door)|Run)>0,TEXT("walk through paired door"));
        if (Step==540)
        {
            Expect(FVector::Dist2D(Pos,Top)<50 && Movement->IsMovingOnGround() &&
                FMath::Abs(Pos.Z-Pawn->GetSimpleCollisionHalfHeight()-Top.Z)<6,TEXT("climb stair onto walkway"));
            Player->SetControlRotation((Start-Pos).Rotation());
        }
        if (Step==570) Pressed.Add(EKeys::F1);
        if (Step==575)
        {
            Expect(bOpen,TEXT("builder F1 open"));
            Pressed.Add(EKeys::R);
        }
        if (Step==600)
        {
            Expect(!bOpen && FVector::Dist2D(Pos,Start)<25,TEXT("return to blockout start"));
            FinishTest();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")) && (Step==38 || Step==245 || Step==558))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Builder%d"),Step),true,false);
        return;
    }
    if (!bLineOnly && Scenario != "Workshop")
    {
        if (Step == 20)
        {
            Expect(!Field.Throwables.IsEmpty() && !Field.Kits.IsEmpty(), TEXT("portable pickup bindings"));
            if (bTestFailed) { FinishTest(); return; }
            Health = 12;
            Player->SetControlRotation((Part(Field.Kits[0])->GetActorLocation() - Eye).Rotation());
        }
        if (Step == 23 || Step == 29) Pressed.Add(EKeys::E);
        if (Step == 26)
        {
            Expect(Health == 100, TEXT("portable first aid"));
            Player->SetControlRotation((Part(Field.Throwables[0].Name)->GetActorLocation() - Eye).Rotation());
        }
        if (Step == 32)
        {
            Expect(Field.bHeld, TEXT("portable throwable"));
            FinishTest();
        }
        return;
    }
    if (Step == 170)
    {
        Expect(Station.Phase == "Wait", TEXT("conveyor scan"));
        Player->SetControlRotation((FVector(91, 28, 144) - Eye).Rotation());
    }
    if (Step == 185)
        Pressed.Add(EKeys::LeftMouseButton);
    if (Step == 190)
    {
        Expect(Station.Phase == "Good", TEXT("inspection accepted"));
        if (bLineOnly)
        {
            FinishTest();
            return;
        }
        Pressed.Add(EKeys::F1);
    }
    if (Step == 191) Expect(bPeaceful,TEXT("Workshop defaults to peaceful patrol"));
    if (Step >= 191 && Step <= 195) TestRetroControls(Step - 191);
    if (Step == 197) Pressed.Add(EKeys::P);
    if (Step == 198) Expect(!bPeaceful,TEXT("Enable pursuit explicitly for the hostile test"));
    if (Step == 195)
        Pressed.Add(EKeys::Eight);
    if (Step == 200)
        Pressed.Add(EKeys::Nine);
    if (Step == 205)
        Pressed.Add(EKeys::Two);
    if (Step == 210)
    {
        Expect(bNoise && bVision && bOpen, TEXT("F1 perception controls"));
        Pressed.Add(EKeys::F1);
    }
    if (Step == 230 || Step == 715)
        Pressed.Add(EKeys::E);
    if (Step == 240)
        Pressed.Add(EKeys::F2);
    if (Step == 300)
        Expect(Hiding.bHidden && Player->IsMoveInputIgnored(), TEXT("locker entry"));
    if (Step == 700)
        Expect(Robot.Frame == 216 && !Robot.Last.IsSet() && !Robot.bCaught && !Robot.bVisible,
               TEXT("breach and concealed patrol"));
    if (Step == 790)
    {
        Expect(!Hiding.bHidden && !Player->IsMoveInputIgnored(), TEXT("locker exit"));
        Action("restart");
    }
    if (Step == 810 || Step == 845 || Step == 890)
        Pressed.Add(EKeys::C);
    if (Step >= 845 && Step <= 870)
        Held.Add(EKeys::C);
    if (Step == 830)
        Expect(Movement->MaxWalkSpeed == 115, TEXT("sneak"));
    if (Step >= 866 && Step < 890)
        Pawn->AddMovementInput(FVector(0, -1, 0), 1);
    if (Step == 889)
    {
        UE_LOG(LogTemp, Display, TEXT("Factory crawl speed %f limit %f"), Pawn->GetVelocity().Size2D(),
               Movement->MaxWalkSpeed);
        Expect(FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), 80., 1.) && NoiseRadius == 0,
               TEXT("quiet crawl at 80 cm/s"));
    }
    if (Step == 910)
        Held.Add(EKeys::LeftShift);
    if (Step == 911)
        Expect(Movement->MaxWalkSpeed == 500, TEXT("sprint"));
    if (Step == 1440)
    {
        Expect(HasDied(), TEXT("pursuit and death"));
        Pressed.Add(EKeys::R);
    }
    if (Step == 1460)
    {
        Expect(!HasDied() && Robot.Frame < 20 && !Player->IsMoveInputIgnored(), TEXT("retry"));
        Expect(Robot.CanNavigate({-470,0,2},{-500,2470,2}), TEXT("navigation from workshop to test hall"));
        bNoise = bVision = false;
        Pressed.Add(EKeys::F1);
    }
    if (Step == 1462) Pressed.Add(EKeys::P);
    if (Step == 1465) Pressed.Add(EKeys::F3);
    if (Step == 1480)
        Expect(bPeaceful && !bOpen && Pawn->GetActorLocation().Y > 2100, TEXT("peaceful and arena shortcut"));
    if (Step == 1490) Action("StartMedical");
    if (Step == 1505) Pressed.Add(EKeys::E);
    if (Step == 1510)
    {
        Expect(Health == 100 && Part("Aid0")->IsHidden() && !Part("Aid1")->IsHidden(), TEXT("independent health kits"));
        Action("StartRange");
    }
    if (Step == 1525) Pressed.Add(EKeys::E);
    if (Step == 1530)
    {
        Expect(Field.bHeld, TEXT("range pickup"));
        Player->SetControlRotation({32,89.4,0});
    }
    if (Step >= 1535 && Step <= 1565) Held.Add(EKeys::RightMouseButton);
    if (Step == 1565) Pressed.Add(EKeys::LeftMouseButton);
    if (Step == 1605) Player->SetControlRotation({-4,90,0});
    if (Step == 1640)
    {
        Expect(Scored.Num() == 1, TEXT("range target"));
        Action("StartClimb");
    }
    if (Step == 1670)
    {
        Action("StartCrawl");
        Place({-1080,2590,98},90);
    }
    if (Step > 1672 && Step < 1720) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 1720)
    {
        Expect(Pawn->GetActorLocation().Y < 2720, TEXT("standing blocked"));
        Pressed.Add(EKeys::C);
    }
    if (Step >= 1720 && Step < 1750) Held.Add(EKeys::C);
    if (Step >= 1750 && Step <= 2540) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 2049)
        Expect(Pawn->GetActorLocation().Y > 2920, TEXT("crawl under duct"));
    if (Step == 2052) Action("quick");
    if (Step == 2100)
    {
        Expect(Drill.Remaining > 0, TEXT("practice quicktime window"));
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Step == 2110)
    {
        Expect(DrillTime < 0 && Drill.Remaining < 0, TEXT("practice quicktime success"));
        Expect(Movement->IsMovingOnGround(),TEXT("drill consumes Space"));
        Action("refill");
        Expect(!Part("Aid0")->IsHidden() && Scored.IsEmpty(), TEXT("station reset"));
        Expect(!Robot.Last && !Robot.bCaught && !Robot.bVisible && !Robot.bHeard, TEXT("peaceful ignores player"));
    }
    if (Step == 2542)
    {
        Expect(Pawn->GetActorLocation().Y > 3480, TEXT("crawl through lower duct"));
        Place({-500,1885,98},90);
        Player->SetControlRotation({-12,90,0});
    }
    if (Step==2548 && Access.Blocks()) Pressed.Add(EKeys::E);
    if (Step==2595) Expect(!Access.Blocks(),TEXT("Hall entrance opens from the pump side"));
    if (Step > 2587 && Step < 2640) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 2642)
    {
        Expect(Pawn->GetActorLocation().Y > 2140, TEXT("walk through hall entrance"));
        Robot.Position = FVector2D(-500,2025);
        Robot.Floor = 0;
        Robot.Heading = UE_DOUBLE_PI / 2;
        Place({-500,2230,98},-90);
    }
    if (Step == 2646)
    {
        Expect(!Robot.Last && !Robot.bVisible && !Robot.bCaught, TEXT("peaceful encounter"));
        Pressed.Add(EKeys::F1);
    }
    if (Step == 2648) Pressed.Add(EKeys::P);
    if (Step == 2652)
    {
        Expect(!bPeaceful && Robot.Last.IsSet() && Robot.bVisible, TEXT("resume pursuit"));
        Pressed.Add(EKeys::P);
    }
    if (Step == 2657)
    {
        Expect(bPeaceful && !Robot.Last && !Robot.bHeard && !Robot.bVisible && !Robot.bCaught,
               TEXT("peaceful interrupts pursuit"));
        Pressed.Add(EKeys::F1);
    }
    if (Step == 2660) Action("quick");
    if (Step == 2790)
    {
        Expect(DrillTime < 0 && Drill.Remaining < 0, TEXT("practice quicktime timeout"));
        Action("StartArena");
        RestoreVitals();
        Worker.RefillSprint();
    }
    if (Step == 2800 || Step == 2810) Pressed.Add(EKeys::SpaceBar);
    if (Step == 2819)
        Expect(Movement->IsFalling() && FMath::IsNearlyEqual(Pawn->GetActorLocation().Z,178.,4.), TEXT("80 cm single jump"));
    if (Step == 2840)
        Expect(Movement->IsMovingOnGround() && NoiseRadius >= 900, TEXT("audible landing"));
    if (Step == 2834) Expect(Lamp.Ready() && Worker.Value("torch") == TEXT("Off"),
                              TEXT("Workshop starts with the campaign flashlight off"));
    if (Step == 2835 || Step == 2839) Pressed.Add(EKeys::L);
    if (Step == 2837) Expect(Worker.Value("torch") == TEXT("On"),TEXT("flashlight on"));
    if (Step == 2841) Expect(Worker.Value("torch") == TEXT("Off"),TEXT("flashlight off"));
    if (Step == 2842) Pressed.Add(EKeys::C);
    if (Step == 2846) Pressed.Add(EKeys::SpaceBar);
    if (Step == 2858)
    {
        Expect(Movement->IsMovingOnGround(),TEXT("no crouched jump"));
        Expect(Worker.Rig.Ready(),TEXT("worker skeleton ready"));
        Action("StartArena");
        Place({-400,2850,98},90);
        Action("orbit");
    }
    if (Step == 2890) Pressed.Add(EKeys::C);
    if (Step > 2900 && Step < 2970) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 2960) Pressed.Add(EKeys::C);
    if (Step >= 2960 && Step <= 2985) Held.Add(EKeys::C);
    if (Step >= 3000 && Step < 3200) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 3065) Pressed.Add(EKeys::V);
    if (Step == 3100) Player->SetControlRotation({-25,90,0});
    if (Step == 3200) Pressed.Add(EKeys::C);
    if (Step == 3230) Player->SetControlRotation({-78,90,0});
    if (Step == 3260)
    {
        Expect(!Worker.Rig.Third && Movement->MaxWalkSpeed == 250,TEXT("return to first person standing"));
        Player->SetControlRotation({0,90,0});
        Action("orbit");
    }
    if (Step == 3280) Pressed.Add(EKeys::SpaceBar);
    if (Step == 3340)
    {
        Action("preview");
        Action("capsule");
        Action("slow");
        Action("pace");
    }
    if (Step == 3350)
    {
        Expect(Worker.Value("preview")==TEXT("Sneak") && FMath::IsNearlyEqual(Movement->MaxWalkSpeed,162.5f),
            TEXT("preview and movement speed"));
        Action("preview");
        Action("slow");
    }
    if (Step == 3360)
    {
        Expect(Worker.Value("preview")==TEXT("Crawl"),TEXT("crawl preview"));
        Action("orbit");
        Action("capsule");
        Action("pace");
        Action("pace");
        Action("jumpHeight");
        Place({-380,3730,98},90);
        RestoreVitals();
        Worker.RefillSprint();
    }
    if (Step >= 3365 && Step < 3404) Pawn->AddMovementInput(FVector(0,1,0),1.);
    if (Step == 3376) Pressed.Add(EKeys::SpaceBar);
    if (Step == 3377 && Meter.IsValid())
    {
        double Fraction = Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn))/SprintCapacity;
        // A fixed-tick recharge may have run between the launch and this sample.
        Expect(Fraction >= .879 && Fraction < .91, TEXT("jump uses 12 percent of sprint capacity"));
    }
    if (Step == 3410)
    {
        Expect(Pawn->GetActorLocation().Z>151 && Movement->IsMovingOnGround(), TEXT("70 cm preset reaches low pallet"));
        Action("jumpHeight");
        Action("jumpHeight");
        Pressed.Add(EKeys::F1);
    }
    if (Step == 3412) Pressed.Add(EKeys::K);
    if (Step == 3415)
    {
        Expect(bExhausted && !bOpen, TEXT("exhaustion enabled through menu"));
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Step == 3419)
    {
        Expect(Movement->IsMovingOnGround(),TEXT("no exhausted jump"));
        RestoreVitals();
        Worker.RefillSprint();
        Action("orbit");
        Place({-1070,3810,98},90);
    }
    const auto &Move = Worker.Rig.Traverse;
    if (Step==3425 || Step==3475 || Step==3558 || Step==3632 || Step==3690 || Step==3774)
        Pressed.Add(EKeys::SpaceBar);
    for (int GripStart : {3495,3710,3792})
        if (Step>=GripStart && Step<=GripStart+15 && (Step-GripStart)%5==0)
            Pressed.Add(EKeys::SpaceBar);
    if (Step==3435) Expect(Move.Kind==ETraverse::StepUp,TEXT("waist step-up"));
    if (Step==3470)
    {
        Expect(!Move.Active() && Movement->IsMovingOnGround() && Pawn->GetActorLocation().Z>199,
               TEXT("standing on 105 cm pallet"));
        Place({-732,3080,98},90);
    }
    if (Step==3494)
        Expect(Move.Kind==ETraverse::PullUp && Move.Phase>.2 && Move.Phase<.34 && Player->IsMoveInputIgnored(),
               TEXT("210 cm jump to hang"));
    if (Step==3553)
    {
        Expect(Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored() &&
               FMath::IsNearlyEqual(Pawn->GetActorLocation().Z,308.,3.),TEXT("standing on 210 cm stack"));
        Place({-1340,2300,98},90);
    }
    if (Step==3575)
        Expect(!Move.Active() && Movement->IsFalling() && Pawn->GetActorLocation().Z<182,TEXT("reject 225 cm"));
    if (Step==3600) Action("StartVault");
    if (Step>=3602 && Step<=3640)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector(0,-1,0),1.);
    }
    if (Step==3642) Expect(Move.Kind==ETraverse::Vault,TEXT("running rail vault"));
    if (Step==3675)
    {
        Expect(!Move.Active() && Movement->IsMovingOnGround() && Pawn->GetActorLocation().Y<2610 &&
               !Player->IsMoveInputIgnored(),TEXT("rail landing and control"));
        Action("orbit");
        Place({-732,3080,98},90);
    }
    if (Step==3770)
    {
        Expect(Pawn->GetActorLocation().Z>304 && !Move.Active(),TEXT("first person pull-up"));
        Place({-840,3810,98},90);
    }
    if (Step==3845)
    {
        Expect(Pawn->GetActorLocation().Z>249 && !Move.Active(),TEXT("155 cm pull-up"));
        Place({505,2290,98},90);
    }
    if (Step==3850) Pressed.Add(EKeys::SpaceBar);
    if (Step==3859)
        Expect(Movement->IsFalling() && !Move.Active(),TEXT("no rail vault from rest"));
    if (Step==3895) Place({-732,3080,98},90);
    if (Step==3900) Pressed.Add(EKeys::SpaceBar);
    if (Step==3912)
    {
        Expect(Move.Active(),TEXT("pull-up ready for interruption test"));
        Worker.Rig.Traverse.Stop(*this,true);
        Expect(!Move.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored() &&
                !Player->IsLookInputIgnored() && Pawn->GetActorLocation().Y<3090, TEXT("interrupted climb restores control"));
        Place({505,2590,98},-90);
        RestoreVitals();
        Worker.RefillSprint();
    }
    if (Step>=3916 && Step<=3952)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector(0,-1,0),1.);
    }
    if (Step==3932) Pressed.Add(EKeys::SpaceBar);
    if (Step==3943) Expect(Move.Kind==ETraverse::Vault,TEXT("first person vault at 94 cm"));
    if (Step==3972)
    {
        Expect(!Move.Active() && Movement->IsMovingOnGround() && Pawn->GetActorLocation().Y<2300,
               TEXT("94 cm rail landing"));
        Place({-732,3080,98},90);
        Worker.RefillSprint();
    }
    if (Step==3980 || Step==4065 || Step==4076 || Step==4160) Pressed.Add(EKeys::SpaceBar);
    if (Step>=3980 && Step<4064) Held.Add(EKeys::SpaceBar);
    if (Step==4064) Expect(Move.Hanging() && Move.Phase<.28,TEXT("holding jump stays on ledge"));
    if (Step==4086) Expect(Move.Hanging() && Move.Phase>.38,TEXT("two taps raise grip partway"));
    if (Step==4148)
    {
        Expect(Move.Hanging() && Move.Phase<.28,TEXT("idle grip settles without falling"));
        Pressed.Add(EKeys::C);
    }
    if (Step==4159)
    {
        Expect(!Move.Active() && !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored() &&
               Pawn->GetActorLocation().Z<105,TEXT("release ledge with C"));
        Action("pullPresses");
        Action("pullPresses");
        Expect(Move.RequiredPresses==2,TEXT("adjust grip presses"));
    }
    if (Step==4180 || Step==4186) Pressed.Add(EKeys::SpaceBar);
    if (Step==4245)
    {
        Expect(!Move.Active() && Pawn->GetActorLocation().Z>304,TEXT("two tap climb after release"));
        RestoreVitals();
        Place({-1070,3810,98},90);
        Expect(FMath::IsNearlyEqual(SprintCapacity,3.75) && Meter.IsValid() &&
               Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn))>3.74,
               TEXT("worker sprint reserve"));
        Expect(Breaths.Num()==4 && !Breaths.ContainsByPredicate([this](FName Name) {
            return !Sounds.FindRef(Name) || Sounds.FindRef(Name)->GetDuration()<2.;
        }),TEXT("worker breathing takes loaded"));
    }
    if (Step==4250 || Step==4305) Pressed.Add(EKeys::SpaceBar);
    if (Step==4261) Expect(Move.Kind==ETraverse::StepUp && !Worker.Rig.Third,TEXT("first person support on low crate"));
    if (Step==4299)
    {
        Expect(!Move.Active() && Pawn->GetActorLocation().Z>199,TEXT("first person step complete"));
        Place({-732,3080,98},90);
        RestoreVitals();
    }
    if (Step==4450 && Meter.IsValid())
    {
        double Energy=Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn));
        Expect(Move.Hanging() && !bExhausted && Energy>1.3 && Energy<1.6,TEXT("grip drains without recharge"));
    }
    if (Step==4545) Expect(Move.Hanging() && !bExhausted,TEXT("full reserve hangs for five seconds"));
    if (Step==4560)
    {
        Expect(Move.Slip>0 && bExhausted && NextBreath>Time,TEXT("depletion starts slip and breath"));
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Step==4566) Expect(!Move.Active() && Movement->IsFalling() && Movement->Velocity.Z<0,TEXT("gravity after slipping"));
    if (Step==4587)
    {
        Expect(bExhausted && Movement->IsMovingOnGround() && Pawn->GetActorLocation().Z<105 &&
               !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored(),TEXT("slip lands with control"));
        Place({-732,3080,98},90);
        RestoreVitals();
    }
    if (Step==4593 && Meter.IsValid())
    {
        Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn),SprintCapacity*.27);
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Step==4620) Expect(Move.Hanging(),TEXT("tired worker grabs ledge"));
    if (Step==4678) Expect(!Move.Active() && bExhausted && Movement->IsMovingOnGround(),TEXT("partial stamina slips sooner"));
    if (Step == 4710)
    {
        Action("locker");
        bPeaceful = bLethal = false;
        Robot.Position = FVector2D(-500, 300);
        Robot.Floor = 0;
        Robot.Heading = UE_DOUBLE_PI / 2;
        Action("bait");
        Player->SetControlRotation({-45, 180, 0});
    }
    if (Step == 4713)
    {
        Expect(Field.bHeld, TEXT("debug throwable in hand"));
        Held.Add(EKeys::RightMouseButton);
        Pressed.Add(EKeys::LeftMouseButton);
    }
    if (Step == 4735)
    {
        Expect(Robot.bInvestigating && Robot.Vigilance > 0, TEXT("impact heard behind robot"));
    }
    if (Step == 4736)
    {
        Player->SetControlRotation({0,180,0});
        Robot.Heading = -UE_DOUBLE_PI / 2;
        Robot.Position = FVector2D(-478, 225);
    }
    if (Step == 4739)
    {
        Expect(Robot.bVisible && !Robot.bInvestigating, TEXT("sight overrides impact"));
        Pressed.Add(EKeys::E);
    }
    if (Step == 4803)
        Expect(Hiding.bHidden && Robot.SearchLocker == Hiding.Locker, TEXT("witness remembers exact locker"));
    if (Step == 4940)
    {
        Expect(!Hiding.bHidden && Hiding.Transition < 0 && !Player->IsMoveInputIgnored() &&
               !Player->IsLookInputIgnored() && Pawn->GetActorEnableCollision(), TEXT("forced locker exit"));
        bPeaceful = bLethal = true;
    }
    if (Step==5090)
    {
        Expect(!bExhausted && Fatigue==0,TEXT("grip exhaustion recovers"));
        Action("StartArena");
        RestoreVitals();
    }
    if (Step>=5094 && Step<5290)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector(0,Step<5210 ? 1 : -1,0),1.);
    }
    if (Step==5245)
        Expect(!bExhausted && Pawn->GetVelocity().Size2D()>350,TEXT("still sprinting after 3.35 seconds"));
    if (Step==5290)
    {
        Expect(bExhausted && NextBreath>Time,TEXT("extended sprint exhausts and plays breath"));
        FinishTest();
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("FactoryShots")) &&
        (Step == 3437 || Step == 3441 || Step == 3493 || Step == 3517 || Step == 3527 || Step == 3645 || Step == 3648 ||
         Step == 4256 || Step == 4259 || Step == 4262 || Step == 4265 || Step == 4268 || Step == 4271 ||
         Step == 4264 || Step == 4266 || Step == 4273 || Step == 4275 || Step == 4280 ||
         Step == 4545 || Step == 4560 || Step == 4567 ||
         Step == 3939 || Step == 3941 || Step == 3943 || Step == 3946 || Step == 3950 ||
         Step == 3696 || Step == 3703 || Step == 3708 || Step == 3714 || Step == 3720 || Step == 3725 ||
         Step == 3731 || Step == 3736 || Step == 3743 || Step == 3748 || Step == 3755 || Step == 3792 || Step == 3801 ||
         Step == 2885 || Step == 2935 || Step == 3020 || Step == 3090 || Step == 3140 || Step == 3250 || Step == 3295 ||
         Step == 1485 || Step == 1501 || Step == 1521 || Step == 1555 || Step == 1630 ||
         Step == 1658 || Step == 1690 || Step == 1865 || Step == 2040 || Step == 2320 || Step == 2550))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sandbox%d"), Step), true, false);
}
#endif
