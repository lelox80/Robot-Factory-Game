#include "SecurityDoor.h"
#include "FactoryGame.h"
#include "Camera/CameraActor.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// Inputs are injected after sampling, before the normal Workshop frame at 45 Hz.
void FSecurityDoor::Test(int Step)
{
    // Optional real-time motion review, sampled at 15 fps from the 45 Hz run.
    static const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("DoorReel"));
    if (Reel && Step%3==0 && ((Step>=30 && Step<=255) || (Step>=477 && Step<=726) ||
        (Step>=1506 && Step<=2028)))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ShoulderFrame-%04d"),Step),false,false);
    auto Shot=[](const TCHAR* Name,bool UI=false){
        if (!Reel && FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("Door-"))+Name,UI,false);
    };
    auto HoldKey=[&](FKey Key,int First,int Last){
        if (Step==First) G->Pressed.Add(Key);
        if (Step>=First && Step<=Last) G->Held.Add(Key);
    };
    auto ClosedSight=[&](){
        FHitResult Hit;
        G->World->LineTraceSingleByChannel(Hit,Origin+FVector(0,51,150),Origin+FVector(0,-51,150),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,G->Pawn));
        return Hit.GetActor()==Leaf;
    };
    auto Crosses=[&](){
        return Intersects(FVector2D(Origin)-FVector2D(0,94),FVector2D(Origin)+FVector2D(0,94),34.);
    };
    auto Released=[&](){
        return !Busy() && G->Player->GetViewTarget()==G->Pawn && !G->Player->IsMoveInputIgnored() &&
               !G->Player->IsLookInputIgnored();
    };
    if (Step==5) Jump();
    if (Step==27)
    {
        G->Expect(Blocks() && !Barred() && !Broken() && ClosedSight(),TEXT("Steel door occludes sight on a cold start"));
        G->Expect(Crosses() && InReach(),TEXT("Closed leaf blocks the central capsule and is within reach"));
        Shot(TEXT("Hall"));
    }
    HoldKey(EKeys::RightMouseButton,32,55);
    if (Step==45)
    {
        G->Expect(Peeking() && G->Player->GetViewTarget()==Scope && G->Player->IsMoveInputIgnored() &&
                  G->Player->IsLookInputIgnored(),TEXT("Hold RMB to look through the keyhole"));
        G->Expect(Scope->GetActorLocation().Y<Origin.Y && Scope->GetActorForwardVector().Y<-.92 &&
                  G->Pawn->GetActorLocation().Y>Origin.Y+100 && ClosedSight(),
                  TEXT("Live view crosses the door while operator stays behind it"));
        Shot(TEXT("Keyhole"),true);
    }
    if (Step==59) G->Expect(Released(),TEXT("Release keyhole restores the operator and mouse"));
    if (Step==64) G->Expect(G->Sounds.Contains("Latch"),TEXT("Workshop handle has local sound"));
    HoldKey(EKeys::E,65,123);
    if (Step==79)
    {
        G->Expect(Grabbing && Hands.Contacts==1 && Weight>.94 && Angle==0,TEXT("Hand grips the lever before swing"));
        Shot(TEXT("Grasp"));
    }
    if (Step==88)
    {
        G->Expect(Angle==0 && Grip>.9 && !Tapped,TEXT("Holding E alone keeps the latch down"));
        Shot(TEXT("Latch"));
    }
    HoldKey(EKeys::W,89,116);
    if (Step==120)
    {
        G->Expect(Grabbing && Angle< -27. && Angle> -32. && Hands.Contacts==1 &&
                  G->Pawn->GetActorLocation().Y<Origin.Y+55,TEXT("Forward steps into arc with hand on lever"));
        Shot(TEXT("Push"),true);
    }
    if (Step==137)
    {
        G->Expect(Released() && Angle< -27. && Angle> -32. && Angle==Goal && Blocks(),
                  TEXT("Releasing a feathered door leaves it ajar"));
        Shot(TEXT("Crack"));
    }
    HoldKey(EKeys::RightMouseButton,139,142);
    if (Step==141) G->Expect(!Peeking(),TEXT("Ajar leaf does not teleport the viewpoint"));
    HoldKey(EKeys::LeftMouseButton,145,187);
    HoldKey(EKeys::S,165,180);
    if (Step==180) Shot(TEXT("Draw"));
    if (Step==201) G->Expect(Released() && Angle< -9 && Angle> -17 && Angle==Goal,
                            TEXT("Hold left mouse and back up to draw it partly shut"));
    HoldKey(EKeys::E,206,206);
    if (Step==252) G->Expect(Angle==0 && ClosedSight() && Released(),TEXT("Tap E to latch from a gap"));
    HoldKey(EKeys::LeftMouseButton,255,255);
    if (Step==267)
    {
        G->Expect(Hands.Contacts==1 && Weight>.91 && Tapped,TEXT("Click plays the hand animation too"));
        Shot(TEXT("Click"));
    }
    if (Step==303)
    {
        G->Expect(!Blocks() && Angle< -85. && !ClosedSight() && !Crosses() && Released(),TEXT("One click clears the nav lane"));
        Shot(TEXT("Open"));
        G->Place(Origin+FVector(0,-125,98),90);
        G->Player->SetControlRotation({-12,90,0});
        // Try the same movement with a shoulder in the swing and no interaction assist.
        Goal=0.;
    }
    if (Step==317)
    {
        G->Expect(Angle< -53. && Goal==Angle,TEXT("A shoulder in the swing path stops the leaf"));
        G->Place(Origin+FVector(0,-181,98),90);
        G->Player->SetControlRotation({-12,90,0});
    }
    HoldKey(EKeys::E,321,321);
    if (Step==376) G->Expect(Blocks() && Angle==0 && Released(),TEXT("Pump side closes a fully open door"));
    HoldKey(EKeys::RightMouseButton,378,398);
    if (Step==393)
    {
        G->Expect(Peeking() && Scope->GetActorLocation().Y>Origin.Y && Scope->GetActorForwardVector().Y>.92,
                  TEXT("Reverse keyhole points into the test hall"));
        Shot(TEXT("Reverse"),true);
    }
    HoldKey(EKeys::B,406,406);
    if (Step==410)
    {
        G->Expect(!Barred() && !Rolling && Destination==0,TEXT("Cart cannot be moved from the wrong side"));
        G->Place(Origin+FVector(0,-125,98),90);
        G->Player->SetControlRotation({-12,90,0});
    }
    HoldKey(EKeys::E,414,414);
    if (Step==431) Shot(TEXT("LeftGrip"));
    if (Step==463)
    {
        G->Expect(!Blocks() && Angle>85. && !ClosedSight(),TEXT("Pump side opens away from the player"));
        Jump();
    }
    HoldKey(EKeys::B,474,474);
    if (Step==499)
    {
        G->Expect(Rolling && Hands.Contacts==2 && Slide==0,TEXT("Both hands on rail before wheels roll"));
        Shot(TEXT("Brace"));
    }
    if (Step==536)
    {
        G->Expect(Slide>.4 && Slide<.8 && !Barred() && Hands.Contacts==2,TEXT("Step with the loaded tool cart"));
        Shot(TEXT("Rolling"));
    }
    HoldKey(EKeys::E,592,592);
    if (Step==596)
    {
        G->Expect(Barred() && Released() && Angle==0 && Goal==0 && Cart->GetActorEnableCollision() &&
                  FMath::Abs(Cart->GetActorLocation().X-Origin.X)<1.,TEXT("Cabinet physically bars the leaf"));
        OpenForPatrol(FVector2D(Origin)-FVector2D(0,120));
        G->Expect(Goal==0,TEXT("A peaceful patrol cannot bypass a barricade"));
        Shot(TEXT("Barricade"));
    }
    HoldKey(EKeys::B,606,606);
    if (Step==658)
    {
        G->Expect(Hands.Contacts==2 && Slide>.3 && Slide<.7,TEXT("Hold the rail when pulling back"));
        Shot(TEXT("Unbrace"));
    }
    if (Step==735)
    {
        G->Expect(!Barred() && Slide==0 && Cart->GetActorLocation().X>Origin.X+140 && Released() && InReach(),
                  TEXT("Slide the cart back to its parking spot"));
        Jump(true);
    }
    // Remaining tests retain their relative timing across the two damage sequences.
    Step-=263;
    const FVector2D Attacker=FVector2D(Origin)-FVector2D(0,105);
    if (Step>=485 && Step<=565 && (Step-485)%20==0)
    {
        const int Count=(Step-485)/20+1;
        const bool Through=Strike(Attacker);
        G->Expect(Blows()==Count && Through==(Count==5) && ClosedSight()!=Through && Blocks()!=Through,
                  TEXT("Barricade holds until the fifth distinct blow"));
    }
    if (Step==540) Shot(TEXT("Buckle"));
    if (Step==600)
    {
        G->Expect(Broken() && !Crosses() && !Strike(Attacker),TEXT("Breach clears both obstructions and ignores more damage"));
        Shot(TEXT("Broken"));
    }
    if (Step==605)
    {
        Reset();
        G->Expect(Blows()==0 && Blocks() && ClosedSight() && Crosses() && !Barred() && Cart->GetActorEnableCollision(),TEXT("Reset repairs and clears the cart"));
    }
    if (Step==620 || Step==640) G->Expect(!Strike(Attacker) && Blocks(),TEXT("Unbraced door resists the first two hits"));
    if (Step==660) G->Expect(Strike(Attacker) && Broken(),TEXT("Third hit breaks unbraced door"));
    if (Step==690) Jump();
    HoldKey(EKeys::RightMouseButton,700,707);
    if (Step==708)
    {
        G->Expect(Peeking(),TEXT("Repaired keyhole is usable again"));
        Reset();
        G->Expect(Released() && Angle==0 && !Broken(),TEXT("Reset exits a live peek without leaking input locks"));
    }
    // No repositioning between the click, its reversal and the slow round trip.
    HoldKey(EKeys::E,715,715);
    if (Step==770) G->Expect(Angle< -88 && Released(),TEXT("Tap E opens from the hall"));
    HoldKey(EKeys::LeftMouseButton,771,771);
    if (Step==807) Shot(TEXT("PullClosed"));
    if (Step==835) G->Expect(ClosedSight() && Angle==0 && Released(),TEXT("Click again closes without a shoulder jam"));
    HoldKey(EKeys::LeftMouseButton,840,949);
    HoldKey(EKeys::W,855,949);
    if (Step==963) G->Expect(Released() && Angle< -88 && InReach(),TEXT("Full slow swing allows immediate re-grip"));
    HoldKey(EKeys::E,965,1076);
    HoldKey(EKeys::S,980,1076);
    if (Step==1018)
    {
        const auto Point=Leaf->GetActorTransform().TransformPositionNoScale({36,13,1});
        G->Expect(Angle< -34 && Angle> -60 && Hands.Contacts==1 && FVector::Dist2D(Point,G->Pawn->GetActorLocation())<83.,
            TEXT("Step back with the moving handle on the near side"));
        Shot(TEXT("Backstep"));
    }
    if (Step==1091)
    {
        G->Expect(Released() && Angle==0 && ClosedSight(),TEXT("Hold and pull closes from fully open"));
        G->Place(Origin+FVector(85,60,98),-145);
        G->Player->SetControlRotation({-20,-145,0});
    }
    HoldKey(EKeys::B,1097,1097);
    if (Step==1145)
        G->Expect(Rolling && Hands.Contacts==2 && G->Pawn->GetActorLocation().Y>Origin.Y+134,
                  TEXT("Angled approach clears the side of the cabinet"));
    if (Step==1230)
    {
        G->Expect(Released() && Barred(),TEXT("Finish the angled push without blocking the operator"));
    }

    // Try the alternate fixture through the real menu. Do not teleport the
    // operator between clearing, replacing and opening the barricade.
    HoldKey(EKeys::F1,1232,1232);
    HoldKey(EKeys::F10,1235,1235);
    auto CabinetContact=[&](double Direction)
    {
        const FVector Offset=G->Pawn->GetActorLocation()-CabinetBase(Slide);
        UE_LOG(LogTemp,Display,TEXT("Cabinet direction %.0f, offset %s, contacts %d, travel %.3f, load %.2f"),
            Direction,*Offset.ToString(),Hands.Contacts,Slide,Weight);
        return TallCabinet && Rolling && Weight>.98 && Hands.Contacts>=1 &&
            FMath::Abs(Offset.X+Direction*94.)<6. && FMath::Abs(Offset.Y-6.)<6.;
    };
    if (Step==1244)
    {
        G->Expect(TallCabinet && Barred() && InReach() && !G->bOpen && Cabinet->IsHidden(),
                  TEXT("F1 cabinet replaces only the wheeled barricade"));
        auto Sees=[&](double X,AActor* Expected)
        {
            FHitResult Hit;
            G->World->LineTraceSingleByChannel(Hit,G->Eye,Origin+FVector(X,0,117),
                ECC_Visibility,FCollisionQueryParams(NAME_None,false,G->Pawn));
            return Hit.GetActor()==Expected;
        };
        G->Expect(Sees(47,Leaf) && Sees(-42,Cart),TEXT("Steel case blocks the passage but exposes the handle"));
        Shot(TEXT("Cabinet"));
    }
    HoldKey(EKeys::B,1250,1250);
    if (Step==1323)
    {
        G->Expect(CabinetContact(1.) && Slide==1.,TEXT("Plant right shoulder before breaking the cabinet loose"));
        Shot(TEXT("Plant"));
    }
    HoldKey(EKeys::F1,1361,1361);
    if (Step==1378)
    {
        G->Expect(!G->bOpen && CabinetContact(1.) && Slide>.30 && Slide<.70,TEXT("Right shoulder and feet track the cabinet out of the doorway"));
        Shot(TEXT("Clear"));
    }
    if (Step==1430) Shot(TEXT("Settle"));
    if (Step==1497)
    {
        G->Expect(TallCabinet && Released() && !Barred() && Slide==0 && InReach() &&
            Cart->GetActorLocation().X>Origin.X+150,TEXT("Door is in reach after shouldering the cabinet aside"));
        Shot(TEXT("Parked"));
    }
    HoldKey(EKeys::B,1505,1505);
    if (Step==1587)
    {
        G->Expect(CabinetContact(-1.) && Slide==0.,TEXT("Walk around and brace the opposite shoulder"));
        Shot(TEXT("Lean"));
    }
    if (Step==1640)
    {
        G->Expect(CabinetContact(-1.) && Slide>.30 && Slide<.70,TEXT("Push back with the left shoulder instead of pulling"));
        Shot(TEXT("Replace"));
    }
    if (Step==1765)
    {
        OpenForPatrol(Attacker);
        G->Expect(TallCabinet && Barred() && Released() && Angle==0 && Goal==0 && InReach(),
            TEXT("Cabinet stops patrol after replacing it"));
        Shot(TEXT("Replaced"));
        G->Player->SetControlRotation((Cart->GetActorLocation()-G->Eye).Rotation());
    }
    HoldKey(EKeys::LeftMouseButton,1771,1771);
    if (Step==1860)
    {
        G->Expect(Rolling && Slide<1. && Slide>0.,TEXT("Click the cabinet directly to move it"));
        Reset();
        G->Expect(!TallCabinet && Released() && !Barred() && !Cabinet->IsHidden() && Slide==0.,
            TEXT("Interrupt shoulder motion and restore the cart and input"));
        Jump(true,true);
    }
    if (Step==1870)
    {
        for (int I=0;I<4;++I) Strike(Attacker);
        G->Expect(!Broken() && Barred() && Blows()==4,TEXT("Heavy barricade withstands four blows"));
        Strike(Attacker);
    }
    if (Step==1915)
    {
        G->Expect(Broken() && !Barred() && Slide==0. && !Crosses() && Released(),
            TEXT("Fifth impact clears the broken door and cabinet"));
        Jump(true,true);
    }
    HoldKey(EKeys::B,1921,1921);
    HoldKey(EKeys::E,2170,2170);
    if (Step==2234)
    {
        G->Expect(TallCabinet && Released() && !Barred() && Angle< -88 && !Crosses(),
            TEXT("Tap the lever after a full shoulder push and walk through"));
        Jump(true,true);
    }
    HoldKey(EKeys::A,2241,2241);
    HoldKey(EKeys::B,2241,2241);
    if (Step==2372)
    {
        G->Expect(ParkingSide<0 && CabinetContact(-1.) && Slide>0 && Slide<1.,
            TEXT("A and B start a leftward shoulder push"));
        Shot(TEXT("SlideLeft"));
    }
    if (Step==2490)
    {
        G->Expect(Released() && !Barred() && Cart->GetActorLocation().X<Origin.X-150 && InReach(),
            TEXT("Cabinet parked left leaves the door and operator clear"));
        Shot(TEXT("LeftPark"),true);
    }
    HoldKey(EKeys::B,2495,2495);
    if (Step==2623) G->Expect(CabinetContact(1.),TEXT("Opposite shoulder replaces from left"));
    if (Step==2770)
    {
        G->Expect(Barred() && Released() && Cart->GetActorLocation().Equals(CabinetBase(1)+FVector(0,0,93),1.),
            TEXT("Left return seats the cabinet at the same stop"));
        Jump();
    }
    auto AimCart=[&](){ G->Player->SetControlRotation((Cart->GetActorLocation()-G->Eye).Rotation()); };
    if (Step==2779) AimCart();
    if (Step==2785)
    {
        G->Expect(AimingAtCabinet() && !TallCabinet,TEXT("Look at the parked tool cart beside the door"));
        Shot(TEXT("CartUse"),true);
    }
    HoldKey(EKeys::E,2787,2787);
    if (Step==2850) G->Expect(Rolling && Hands.Contacts==2,TEXT("E on the cart starts a two-hand push"));
    if (Step==2914)
    {
        G->Expect(Released() && Barred(),TEXT("Cart is engaged without using B"));
        AimCart();
    }
    HoldKey(EKeys::LeftMouseButton,2920,2920);
    if (Step==3060)
    {
        G->Expect(Released() && !Barred() && Slide==0 && InReach(),
            TEXT("Left-click on the cart removes it and returns to the lock"));
        G->FinishTest();
    }
}
#endif
