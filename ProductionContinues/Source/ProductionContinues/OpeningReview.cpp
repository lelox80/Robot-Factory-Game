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
    if((Frame>=101 && Frame<132) || (Frame>=2610 && Frame<2652)) Held.Add(EKeys::E);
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
    case 77: if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch"); Look(Pos("CheckBrace"),{-12,0,0});break;
    case 97: Shot(TEXT("Cart"));break;
    case 112: Shot(TEXT("Reach"));break;
    case 123: Shot(TEXT("Grip"));break;
    case 131: Shot(TEXT("Push"));break;
    case 136: Shot(TEXT("Release"));break;
    case 148: Look(FVector(-157,-212,0),{-5,0,0});break;
    case 160: Pressed.Add(EKeys::E);break;
    case 171: Shot(TEXT("Door"));break;
    case 175: AnnexOpen=true; SwingDoor=1.; Look(Pos("CheckFuse"),{-7,0,0});break;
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
    case 546: Shot(TEXT("Blink"));break;
    case 598: Shot(TEXT("Waking"));break;
    case 706: Shot(TEXT("Dispatch"));break;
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
    case 1177: Look(FVector(4678,820,320),{-15,-89,0});break;
    case 1208: Shot(TEXT("Shift"));break;
    case 1211: Look(Pos("ShiftScreen0")+FVector(0,98,-145),{-15,-90,0});break;
    case 1223: Player->SetControlRotation((Pos("ShiftScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1243: Shot(TEXT("Roster"));break;
    case 1244: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1261: Shot(TEXT("Names"));break;
    case 1265: JumpTo(4); Look(Pos("ControlStand"),{-12,9,0});break;
    case 1297: Shot(TEXT("Seal"));break;
    case 1298: Player->SetControlRotation((Pos("HoldControl")-Eye).Rotation());break;
    case 1299: Pressed.Add(EKeys::E);break;
    case 1316: Player->SetControlRotation({-4,42,0});break;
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
    case 2540: JumpTo(0);break;
    case 2545:
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        Look(Pos("CheckCart"),{-11,0,0});Unbraced=true;Unpin=1.;break;
    case 2604: Shot(TEXT("Load"));break;
    case 2626: Shot(TEXT("CartReach"));break;
    case 2640: Shot(TEXT("CartGrip"));break;
    case 2652: Shot(TEXT("CartPush"));break;
    case 2660: Shot(TEXT("CartRelease"));break;
    case 2683: Shot(TEXT("Cleared"));break;
    case 2705: JumpTo(0);Look(Pos("FuseRoom")+FVector(0,160,0),{-8,-90,0});break;
    case 2735: Shot(TEXT("Annex"));break;
    case 2738: Pressed.Add(EKeys::E); break;
    case 2758: Shot(TEXT("Swing"));break;
    case 2796: Shot(TEXT("OpenAnnex"));break;
    case 2800: JumpTo(1);Look(Pos("InnerPivot")+FVector(-84,-20,-113.4),{-21,6,0});break;
    case 2830: Shot(TEXT("Lever"));break;
    case 2833: Pressed.Add(EKeys::E);break;
    case 2844: Shot(TEXT("LeverDown"));break;
    case 2868: Shot(TEXT("LeverUp"));break;
    case 2871: JumpTo(2);Look(Pos("Top1"),{-16,-36,0});break;
    case 2900: Shot(TEXT("Roof"));break;
    case 2903: Look(Pos("RoofCorner"),{-26,-76,0});break;
    case 2937: Shot(TEXT("Ledge"));break;
    case 2940: Look(Pos("Sill"),{-41,-118,0});break;
    case 2975: Shot(TEXT("Abyss"));break;
    case 2978: Look(Pos("Breach"),{-29,0,0});break;
    case 3012: Shot(TEXT("Breach"));break;
    case 3015: Look(Pos("Start2"),{-19,-35,0});break;
    case 3050: Shot(TEXT("Twist"));break;
    case 3053: JumpTo(5);Look(Pos("Aisle3"),{-5,12,0});break;
    case 3093: Shot(TEXT("Ranks"));break;
    case 3096: Look(Pos("Aisle4"),{-5,-90,0});break;
    case 3132: Shot(TEXT("Channel"));break;
    case 3135: JumpTo(5);ReleaseUnit();Look(Pos("FireStand"),{-7,153,0});break;
    case 3179: Shot(TEXT("Return"));break;
    case 3182: Player->SetControlRotation((Pos("FireSwitch")-Eye).Rotation());break;
    case 3205: Shot(TEXT("Button"));break;
    case 3207: Pressed.Add(EKeys::E);break;
    case 3210: Player->SetControlRotation({6,172,0});break;
    case 3233: Shot(TEXT("Sealing"));break;
    case 3268: Shot(TEXT("Shut"));break;
    case 3271: Player->SetControlRotation({2,0,0});break;
    case 3317: Shot(TEXT("Exit"));break;
    case 3321: JumpTo(0);RailDown=true;Drop=1.;Look(Pos("RoofCorner"),{-24,-78,0});break;
    case 3357: Shot(TEXT("NoPowerLedge"));break;
    case 3360: Look(Pos("Breach"),{-21,0,0});break;
    case 3397: Shot(TEXT("NoPowerBreach"));break;
    case 3401: JumpTo(3);Look(FVector(4770,666,320),{-27,-37,0});break;
    case 3431: Shot(TEXT("Desk"));break;
    case 3435: UE_LOG(LogTemp,Display,TEXT("Opening intro review finished"));FPlatformMisc::RequestExitWithStatus(false,0);break;
    }
    // Optional short, real-time sequences for checking contact and spring return.
    // Preserve the named shots when both requests fall on the same frame.
    static const bool Motion=FParse::Param(FCommandLine::Get(),TEXT("OpeningMotionReview"));
    if (Motion && !FScreenshotRequest::IsScreenshotRequested())
    {
        const auto During=[Frame](int First,int Last,int Step){
            return Frame>=First && Frame<=Last && (Frame-First)%Step==0;
        };
        if (During(91,146,3) ||
            During(2599,2690,3) ||
            During(2730,2795,3) ||
            During(2823,2872,2) ||
            During(3204,3269,3))
            Shot(*FString::Printf(TEXT("Frame%d"),Frame));
    }
}
#endif
