#include "Workshop.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FWorkshop::TestDive(int Step)
{
    static const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("DiveReel"));
    if (Reel && Step%3==0 && Step>=15 && Step<=1380)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("SwimFrame-%04d"),Step),true,false);
    auto Shot=[](const TCHAR* Name){
        if (!Reel && FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("Dive-"))+Name,true,false);
    };
    const FVector P=Pawn->GetActorLocation();
    const double X=-3330.-P.X, Y=P.Y-FFloodHall::CenterY;
    const double H=Pawn->GetSimpleCollisionHalfHeight();
    auto Walk=[&](double Direction){
        Held.Add(EKeys::W);
        if (!Swim.Active()) Pawn->AddMovementInput({Direction,0,0},1);
    };
    auto Between=[Step](int Begin,int End){return Step>=Begin && Step<End;};
    static double Before,NormalCost;
    static FVector Rest;
    if (Step%90==0)
        UE_LOG(LogTemp,Display,TEXT("Dive frame %d at %s speed %.1f active %d under %d air %.3f"),
            Step,*P.ToString(),Swim.Active()?Swim.Speed():Pawn->GetVelocity().Size(),
            int(Swim.Active()),int(Swim.Under()),Swim.Air());

    // Apart from the actual F1 shortcut and a retry, walk and swim the whole route.
    if (Step==4)
    {
        Systems.Second=true; // A pre-existing selection in the other room must survive.
        Pressed.Add(EKeys::F1);
    }
    if (Step==8) Pressed.Add(EKeys::Tab);
    if (Step==15)
    {
        Expect(!bOpen && FMath::Abs(X-250)<3 && FMath::Abs(Y)<3 && Movement->IsMovingOnGround(),
            TEXT("F1 Tab reaches the dry pump landing"));
        Expect(!Swim.Active() && Swim.Air()==1. && !Swim.Drowned(),TEXT("dry start has full air"));
        Expect(Lamp.Ready() && Worker.Value("torch")==TEXT("Off"),TEXT("shadow-casting workshop light starts off"));
        Pressed.Add(EKeys::RightMouseButton);
        Shot(TEXT("Entry"));
    }
    if (Step==22)
    {
        Expect(Sense.Pings==0,TEXT("echo pulse unavailable on land"));
        Pressed.Add(EKeys::L);
    }
    if (Step==29) Expect(Worker.Value("torch")==TEXT("On"),TEXT("L illuminates the approach"));
    if (Between(30,165) && X<740.) Walk(-1.);
    if (Step==170)
    {
        Expect(Swim.Active() && !Swim.Under() && X>700 && X<850 && Swim.Air()==1.,
            TEXT("walk in, float and breathe at the first pool"));
        Shot(TEXT("Surface"));
    }
    if (Step==175) Player->SetControlRotation({-62,180,0});
    if (Between(175,420) && X<2020.) Held.Add(EKeys::W);
    if (Step==180) Expect(Lamp.LagDegrees()>.01 && Lamp.LagDegrees()<=11.1,TEXT("hand lamp trails a dive turn within bounds"));
    if (Step==220)
    {
        Expect(Swim.Under() && P.Z<-240. && Swim.Speed()>210 && !Swim.Fast(),TEXT("look down and swim into depth"));
        Before=Swim.Air();
        Pressed.Add(EKeys::RightMouseButton);
    }
    if (Step==235)
    {
        Expect(Sense.Pings==1,TEXT("submerged right click sends one pulse"));
        Shot(TEXT("Pulse"));
    }
    if (Step==244)
    {
        NormalCost=Before-Swim.Air();
        Before=Swim.Air();
        Player->SetControlRotation({0,180,0});
    }
    if (Between(244,420) && X<2020.) Held.Add(EKeys::LeftShift);
    if (Step==268)
    {
        Expect(Swim.Fast() && Swim.Speed()>325,TEXT("left Shift accelerates swimming"));
        Expect(NormalCost>0. && Before-Swim.Air()>1.4*NormalCost,TEXT("fast strokes use more air over equal time"));
        Shot(TEXT("Intake"));
    }
    if (Step==312)
    {
        Expect(X>1200 && X<1600 && P.Z+H<=-264 && P.Z-H>=-611,TEXT("capsule fits through first submerged bore"));
        Shot(TEXT("Bore"));
        Pressed.Add(EKeys::L);
    }
    if (Step==322)
    {
        Expect(Worker.Value("torch")==TEXT("Off"),TEXT("L extinguishes the light underwater"));
        Pressed.Add(EKeys::L);
    }
    if (Step==425)
    {
        Expect(Swim.Under() && X>2000 && X<2110 && Swim.Air()>.2 && Swim.Air()<.8,
            TEXT("reach the middle shaft with air in reserve"));
        Expect(Sense.Replies==1 && !Sense.Lit,TEXT("a distant pulse returns without waking the machine"));
        Player->SetControlRotation({28,180,0});
        Shot(TEXT("Shaft"));
    }
    if (Between(430,520)) Held.Add(EKeys::SpaceBar);
    if (Step==518)
    {
        Expect(Swim.Active() && !Swim.Under() && Camera->GetComponentLocation().Z>FFloodHall::WaterZ,
            TEXT("space surfaces in the refuge"));
        Player->SetControlRotation({10,-143,0});
    }
    if (Step==550) Shot(TEXT("Refuge"));
    if (Step==595)
    {
        Expect(Swim.Air()==1. && Swim.Speed()<1.,TEXT("the air pocket fully restores breath without drift"));
        Player->SetControlRotation({0,-108,0});
    }
    if (Between(595,625)) Held.Add(EKeys::C);
    if (Step==635)
    {
        Expect(Swim.Under() && P.Z<-205. && CurrentGait()==Factory::EGait::Walk,TEXT("C dives without crouching"));
        Pressed.Add(EKeys::RightMouseButton);
    }
    if (Step==640)
    {
        Expect(Sense.Pings==2 && Sense.Replies==1 && !Sense.Lit,TEXT("nearby receiver waits before responding"));
    }
    if (Step==656) Shot(TEXT("Listen"));
    if (Step==717)
    {
        Expect(Sense.Replies==2 && Sense.Lit,TEXT("the machine lights up and answers the second pulse"));
        Shot(TEXT("Reply"));
    }

    // Strafe into the offset passage and deliberately press against its roof.
    if (Step==724) Player->SetControlRotation({0,180,0});
    if (Between(725,762)) Held.Add(EKeys::A);
    if (Between(765,805)) Held.Add(EKeys::LeftControl);
    if (Step==810)
    {
        Expect(Y>160 && Y<205 && P.Z<-390.,TEXT("strafe and Ctrl align with the offset intake"));
        Shot(TEXT("Offset"));
    }
    if (Between(810,925) && X<2750.)
    {
        Held.Add(EKeys::W);
        Held.Add(EKeys::RightShift);
    }
    if (Step==844) Expect(Swim.Fast() && Swim.Speed()>325,TEXT("right Shift accelerates swimming"));
    if (Between(929,981)) Held.Add(EKeys::SpaceBar);
    if (Step==980)
    {
        Expect(X>2650 && X<2900 && Swim.Under() && P.Z+H<=-239 && P.Z+H>-247,
            TEXT("real overhead collision prevents surfacing inside the second bore"));
        Shot(TEXT("Return"));
    }
    if (Between(985,1175) && X<3580.) Held.Add(EKeys::W);
    if (Step==1175)
        Expect(X>3500 && X<3700 && Swim.Under() && Swim.Air()>.05,TEXT("swim out past the second lintel"));
    if (Between(1175,1240)) Held.Add(EKeys::SpaceBar);
    if (Step==1240)
    {
        Expect(!Swim.Under() && Swim.Active(),TEXT("breathe again beyond the offset tunnel"));
        Shot(TEXT("Exit"));
    }
    if (Between(1240,1320) && X<3930.) Held.Add(EKeys::W);
    if (Between(1320,1370)) Held.Add(EKeys::SpaceBar);
    if (Step==1360) Shot(TEXT("Landing"));
    if (Step==1385)
    {
        Expect(!Swim.Active() && X>4040 && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored(),
            TEXT("space climbs out and restores normal walking on the west deck"));
        Player->SetControlRotation({0,0,0});
        Action("bait");
    }

    // Return from the other bank. Let oxygen run out at rest against the floor.
    if (Step==1395) Expect(Field.bHeld,TEXT("carry a throwable down to the western pool lip"));
    if (Between(1396,1490)) Held.Add(EKeys::RightMouseButton);
    if (Step==1399) Expect(Field.Visible>0,TEXT("aim preview active before entering the water"));
    if (Between(1400,1490) && X>3760.) Walk(1.);
    if (Step==1490) Expect(Swim.Active() && !Field.bHeld && Field.Visible==0,
        TEXT("water entry releases the carried object and hides its trajectory"));
    if (Between(1490,1620)) Held.Add(EKeys::RightControl);
    if (Step==1650)
    {
        Expect(Swim.Under() && P.Z-H>=-611 && P.Z-H<-604,TEXT("right Ctrl dives to the solid pool floor"));
        Rest=P;
    }
    if (Step==2190)
    {
        Expect(P.Equals(Rest,1.) && Swim.Air()<.2 && !Swim.Drowned(),TEXT("holding depth is stable at low air"));
        Shot(TEXT("LowAir"));
    }
    if (Step==2370)
    {
        Expect(Swim.Drowned() && Swim.Air()==0. && HasDied(),TEXT("exhausted air latches blackout until retry"));
        Shot(TEXT("Blackout"));
    }
    if (Step==2380) Pressed.Add(EKeys::R);
    if (Step==2390)
    {
        Expect(!Swim.Active() && !HasDied() && Swim.Air()==1. && FMath::Abs(X-250)<3 && FMath::Abs(Y)<3,
            TEXT("R restarts only the flood route with full air"));
        Expect(Systems.Second && !Player->IsMoveInputIgnored() && Worker.Value("torch")==TEXT("Off"),
            TEXT("retry preserves the selected CCTV feed and restores movement and lamp"));
        Shot(TEXT("Retry"));
    }
    if (Step==2392) Pressed.Add(EKeys::C);
    if (Between(2400,2540) && X<665.)
    {
        Held.Add(EKeys::W);
        if (!Swim.Active()) Pawn->AddMovementInput(FVector(-1,.27,0).GetSafeNormal(),1);
    }
    if (Step==2540)
        Expect(Swim.Active() && Y>35 && X>610 && CurrentGait()==Factory::EGait::Walk,
            TEXT("slow oblique entry clears the rounded lip and releases sneak"));
    if (Between(2540,2580) && X>563.) Held.Add(EKeys::S);
    if (Between(2580,2630)) Held.Add(EKeys::SpaceBar);
    if (Step==2640)
    {
        Expect(X<460 && !Swim.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored(),
            TEXT("backstroke to the first lip and climb onto the east deck after retry"));
        FinishTest();
    }
}
#endif
