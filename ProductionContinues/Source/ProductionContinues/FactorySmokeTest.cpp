#include "Arrival.h"
#include "Workshop.h"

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
void FArrival::TestFrame(int Step)
{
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
        Expect(bHeld, TEXT("stone picked up"));
        Place({1390, -1200, 100}, -1.4);
        Player->SetControlRotation({21.7, -1.4, 0});
    }
    if (Step >= 540 && Step <= 555)
        Held.Add(EKeys::RightMouseButton);
    if (Step == 555)
    {
        Expect(Visible > 0, TEXT("trajectory preview"));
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
    if (Step > 1410 && Window >= 0)
        Pressed.Add(EKeys::SpaceBar);
    if (Step == 1510)
        Expect(bActive, TEXT("belt active"));
    if (Step == 1750)
    {
        Expect(bEscaped && !bLocked && Pawn->GetActorEnableCollision(), TEXT("roll off belt"));
        Action("reset");
        Expect(!bActive && !bReleased && !bPower && !Player->IsMoveInputIgnored(), TEXT("arrival reset"));
        FinishTest();
    }
}
void FWorkshop::TestFrame(int Step)
{
    if (Step == 170)
    {
        Expect(Phase == "Wait", TEXT("conveyor scan"));
        Player->SetControlRotation((FVector(91, 28, 144) - Eye).Rotation());
    }
    if (Step == 185)
        Pressed.Add(EKeys::LeftMouseButton);
    if (Step == 190)
    {
        Expect(Phase == "Good", TEXT("inspection accepted"));
        if (bLineOnly)
        {
            FinishTest();
            return;
        }
        Pressed.Add(EKeys::F1);
    }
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
        Expect(bHidden && Player->IsMoveInputIgnored(), TEXT("locker entry"));
    if (Step == 700)
        Expect(Robot.Frame == 216 && !Robot.Last.IsSet() && !Robot.bCaught && !Robot.bVisible,
               TEXT("breach and concealed patrol"));
    if (Step == 790)
    {
        Expect(!bHidden && !Player->IsMoveInputIgnored(), TEXT("locker exit"));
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
        Expect(FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), 50., 1.) && NoiseRadius == 0,
               TEXT("silent crawl at 50 cm/s"));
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
        FinishTest();
    }
}
#endif
