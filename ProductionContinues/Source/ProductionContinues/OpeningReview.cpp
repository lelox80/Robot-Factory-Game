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
    case 77: if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch"); Look(Pos("CheckBrace")+FVector(-102,0,0),{-12,0,0});break;
    case 97: Shot(TEXT("Cart"));break;
    case 119: Shot(TEXT("Push"));break;
    case 148: Look(FVector(-157,-212,0),{-5,0,0});break;
    case 160: Pressed.Add(EKeys::E);break;
    case 171: Shot(TEXT("Door"));break;
    case 175: Look(Pos("CheckFuse"),{-7,0,0});break;
    case 186: Shot(TEXT("Cabinet"));break;
    case 187: Pressed.Add(EKeys::E);break;
    case 231: Shot(TEXT("Breaker"));break;
    case 260: JumpTo(1);Player->SetControlRotation({-5,-14,0});break;
    case 280: Shot(TEXT("Office"));break;
    case 282: Look(FVector(226,324,0),{-8,158,0});break;
    case 309: Shot(TEXT("Window"));break;
    case 312: JumpTo(2);Look(Pos("Top0")+FVector(0,123,0),{-29,83,0});break;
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
    case 778: JumpTo(0);if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");Look(Pos("FuseRoom")+FVector(-65,-192,0),{-2,-33,0});break;
    case 807: Shot(TEXT("Cable"));break;
    case 810: JumpTo(1);Look(FVector(259,110,0),{-23,39,0});break;
    case 846: Shot(TEXT("Table"));break;
    case 850: JumpTo(0);Look(FVector(-1270,276,0),{12,14,0});break;
    case 881: Shot(TEXT("Escape"));break;
    case 885: Look(Pos("CheckCollect"),{-42,0,0});break;
    case 909: Shot(TEXT("Stone"));break;
    case 912: Pressed.Add(EKeys::E);break;
    case 920: Look(Pos("CheckCast"),{9,0,0});break;
    case 959: Shot(TEXT("Aim"));break;
    case 973: Player->SetControlRotation({8,0,0});break;
    case 1006: Shot(TEXT("Sliding"));break;
    case 1038: Shot(TEXT("Down"));break;
    case 1042: Look(Pos("Climb0")+FVector(-79,0,0),{15,0,0});break;
    case 1064: Shot(TEXT("Climb"));break;
    case 1069: Look(FVector(-2310,-800,0),{10,-29,0});break;
    case 1099: Shot(TEXT("Dock"));break;
    case 1104: JumpTo(1); Look(Pos("InnerDoor")-FVector(102,0,161),{-3,0,0}); break;
    case 1135: Shot(TEXT("Blocked")); break;
    case 1139: JumpTo(3); Look(FVector(4690,2450,0),{8,165,0});break;
    case 1174: Shot(TEXT("Packing"));break;
    case 1177: Look(FVector(4678,772,320),{-9,-89,0});break;
    case 1208: Shot(TEXT("Shift"));break;
    case 1211: Look(Pos("ShiftScreen0")+FVector(0,98,-145),{-15,-90,0});break;
    case 1223: Player->SetControlRotation((Pos("ShiftScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1243: Shot(TEXT("Roster"));break;
    case 1244: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1261: Shot(TEXT("Names"));break;
    case 1265: JumpTo(4); Look(Pos("ControlStand"),{-7,-2,0});break;
    case 1297: Shot(TEXT("Seal"));break;
    case 1299: Pressed.Add(EKeys::E);break;
    case 1316: Player->SetControlRotation({-4,9,0});break;
    case 1363: Shot(TEXT("Vent"));break;
    case 1411: Shot(TEXT("Parting"));break;
    case 1481: Shot(TEXT("Reveal"));break;
    case 1485: Look(Pos("Aisle0")-FVector(162,0,0),{3,-34,0});break;
    case 1515: Shot(TEXT("Aisle"));break;
    case 1519: JumpTo(5);break;
    case 1526: Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1554: Shot(TEXT("Terminal"));break;
    case 1555: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1587: Player->SetControlRotation((Pos("Guard0")+FVector(0,0,133)-Eye).Rotation());break;
    case 1627: Shot(TEXT("Wake"));break;
    case 1678: Shot(TEXT("Red"));break;
    case 1748: Shot(TEXT("Run"));break;
    case 1755: JumpTo(0); Look(Pos("FuseRoom")+FVector(-25,452,0),{0,-90,0});break;
    case 1788: Shot(TEXT("PowerHouse"));break;
    case 1790: JumpTo(1); Look(Pos("Start0"),{9,4,0});break;
    case 1825: Shot(TEXT("Lit"));break;
    case 1828: JumpTo(3);Look(FVector(3220,2400,0),{6,18,0});break;
    case 1865: Shot(TEXT("Wide"));break;
    case 1870: JumpTo(0);if (Worker.Value("torch")==TEXT("On")) Worker.Action("torch"); Look(Pos("CheckFuse"),{-7,0,0});break;
    case 1908: Shot(TEXT("Unlit"));break;
    case 1911: JumpTo(2);break;
    case 1943: Shot(TEXT("FirstRelay"));break;
    case 1945: Look(FVector(1160,1200,800),{0,0,0});break;
    case 1974: Shot(TEXT("SecondRelay"));break;
    case 1978: JumpTo(1); Look(FVector(446,71,0),{-6,19,0});break;
    case 2013: Shot(TEXT("Radio"));break;
    case 2016: Player->SetControlRotation((Pos("Farewell")-Eye).Rotation());break;
    case 2021: Pressed.Add(EKeys::E);break;
    case 2036: Shot(TEXT("Letter"));break;
    case 2040: JumpTo(0);Look(FVector(-1510,-335,0),{-9,-20,0});break;
    case 2072: Shot(TEXT("Evac"));break;
    case 2075: JumpTo(3);Look(Pos("OfficeView"),{-14,133,0});break;
    case 2114: Shot(TEXT("Balcony"));break;
    case 2117: JumpTo(3);Player->SetControlRotation({8,-38,0});break;
    case 2153: Shot(TEXT("Mezzanine"));break;
    case 2157: JumpTo(5);Look(Pos("Aisle0"),{-5,-90,0});break;
    case 2195: Shot(TEXT("Rows"));break;
    case 2198: JumpTo(0);break;
    case 2237: Shot(TEXT("Arrival"));break;
    case 2240: JumpTo(5);break;
    case 2245: Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 2252: Pressed.Add(EKeys::LeftMouseButton);break;
    case 2280: Player->SetControlRotation({-4,-35,0});break;
    case 2465: Shot(TEXT("Seam"));break;
    case 2537: Shot(TEXT("Clearance"));break;
    case 2540: UE_LOG(LogTemp,Display,TEXT("Opening intro review finished"));FPlatformMisc::RequestExitWithStatus(false,0);break;
    }
}
#endif
