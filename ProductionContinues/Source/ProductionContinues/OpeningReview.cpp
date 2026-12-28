#include "FactoryOpening.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"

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
    if(Frame>=196 && Frame<250) Held.Add(EKeys::E);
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
    case 175: Look(FVector(-197,-907,0),{-7,-33,0});break;
    case 217: Shot(TEXT("Breaker"));break;
    case 251: JumpTo(1);Player->SetControlRotation({-5,-14,0});break;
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
    case 815: UE_LOG(LogTemp,Display,TEXT("Opening intro review finished"));FPlatformMisc::RequestExitWithStatus(false,0);break;
    }
}
#endif
