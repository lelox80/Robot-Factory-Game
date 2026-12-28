#include "FactoryOpening.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"

// Exercise the real preview, release and swept flight using the low ballistic arc.
void FFactoryOpening::AimThrow()
{
    const FVector Delta=Pos("Latch")-Eye;
    const double Run=FMath::Sqrt(FMath::Max(1.,Delta.SizeSquared2D()-100.));
    const double Speed=Field.Throwables[Field.Item].Speed;
    double Lo=-.3,Hi=.92;
    for (int I=0;I<16;++I)
    {
        const double A=(Lo+Hi)*.5;
        const double T=(Run-43.*FMath::Cos(A)-12.*FMath::Sin(A))/(Speed*FMath::Cos(A));
        if ((43.+Speed*T)*FMath::Sin(A)-12.*FMath::Cos(A)-490.*T*T<Delta.Z) Lo=A;
        else Hi=A;
    }
    const FRotator Aim(FMath::RadiansToDegrees(Lo),
        Delta.Rotation().Yaw-FMath::RadiansToDegrees(FMath::Atan2(10.,Run)),0.);
    Player->SetControlRotation(Aim);
    Held.Add(EKeys::RightMouseButton);
    if (Field.Visible>0 && (Forward|Aim.Vector())>.9999) Pressed.Add(EKeys::LeftMouseButton);
}

// Short, repeatable director views including the viewport HUD and eyelids.
void FFactoryOpening::IntroReview()
{
    const int Frame=++ShotFrame;
    auto Look=[this](FVector Point,FRotator Angle) {
        Place(Point+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+4),Angle.Yaw);
        Player->SetControlRotation(Angle);
    };
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Intro-"))+Name+TEXT(".png"),true,false);
    };
    if(Frame>=101 && Frame<147) Held.Add(EKeys::E);
    if(Frame>=212 && Frame<260) Held.Add(EKeys::E);
    if(Frame>=939 && Frame<967 && Field.bHeld)
    {
        AimThrow();
        if(Frame<963) Pressed.Remove(EKeys::LeftMouseButton);
    }
    switch(Frame)
    {
    case 45: Shot(TEXT("Gate"));break;
    case 48: Player->SetControlRotation({4,180,0});break;
    case 74: Shot(TEXT("Road"));break;
    case 77: Look(Pos("Obstruction")+FVector(-167,0,0),{-12,0,0});break;
    case 97: Shot(TEXT("Cart"));break;
    case 119: Shot(TEXT("Push"));break;
    case 148: Look(FVector(-157,-212,0),{-5,0,0});break;
    case 160: Pressed.Add(EKeys::E);break;
    case 171: Shot(TEXT("Door"));break;
    case 175: Look(FVector(-206,-942,0),{-7,-23,0});break;
    case 186: Shot(TEXT("Cabinet"));break;
    case 187: Pressed.Add(EKeys::E);break;
    case 231: Shot(TEXT("Breaker"));break;
    case 260: JumpTo(1);Player->SetControlRotation({-5,-14,0});break;
    case 280: Shot(TEXT("Office"));break;
    case 282: Look(FVector(226,324,0),{-8,158,0});break;
    case 309: Shot(TEXT("Window"));break;
    case 312: JumpTo(2);Look(Pos("Top0")+FVector(0,0,0),{0,85,0});break;
    case 339: Shot(TEXT("Access"));break;
    case 341: Look(Pos("Snap")-FVector(510,0,0),{-6,0,0});break;
    case 375: Shot(TEXT("Walkway"));break;
    case 379: Look(Pos("Snap"),{-7,0,0});break;
    case 446: Shot(TEXT("Impact"));break;
    case 501: Shot(TEXT("Blink"));break;
    case 553: Shot(TEXT("Waking"));break;
    case 707: Shot(TEXT("Dispatch"));break;
    case 710: JumpTo(1);Look(FVector(327,-31,0),{-9,37,0});break;
    case 737: Shot(TEXT("Timekeeper"));break;
    case 740: JumpTo(2);Look(Pos("Top1"),{-12,194,0});break;
    case 774: Shot(TEXT("Overlook"));break;
    case 778: JumpTo(0);Look(FVector(-419,-622,0),{-7,0,0});break;
    case 807: Shot(TEXT("Cable"));break;
    case 810: JumpTo(1);Look(FVector(259,110,0),{-23,39,0});break;
    case 846: Shot(TEXT("Table"));break;
    case 850: JumpTo(0);Look(FVector(-1270,276,0),{12,14,0});break;
    case 881: Shot(TEXT("Escape"));break;
    case 885: Look(Pos("Walk12"),{-42,0,0});break;
    case 909: Shot(TEXT("Stone"));break;
    case 912: Pressed.Add(EKeys::E);break;
    case 920: Look(Pos("Walk13"),{9,0,0});break;
    case 959: Shot(TEXT("Aim"));break;
    case 973: Player->SetControlRotation({8,0,0});break;
    case 1006: Shot(TEXT("Sliding"));break;
    case 1038: Shot(TEXT("Down"));break;
    case 1042: Look(Pos("Climb0")+FVector(-79,0,0),{15,0,0});break;
    case 1064: Shot(TEXT("Climb"));break;
    case 1069: Look(FVector(-2310,-800,0),{10,-29,0});break;
    case 1099: Shot(TEXT("Dock"));break;
    case 1104: UE_LOG(LogTemp,Display,TEXT("Opening intro review finished"));FPlatformMisc::RequestExitWithStatus(false,0);break;
    }
}
#endif
