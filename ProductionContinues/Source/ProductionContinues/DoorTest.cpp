#include "SecurityDoor.h"
#include "FactoryGame.h"
#include "Camera/CameraActor.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// Inputs are injected after sampling, before the normal Workshop frame at 45 Hz.
void FSecurityDoor::Test(int Step)
{
    auto Shot=[](const TCHAR* Name,bool UI=false){
        if (FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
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
    HoldKey(EKeys::E,65,90);
    if (Step>=70 && Step<85) MouseSample=5;
    if (Step==87) G->Expect(Grabbing && Angle< -30. && Angle> -41.,TEXT("Holding E and pushing opens a narrow gap"));
    if (Step==100)
    {
        G->Expect(Released() && Angle< -30. && Angle> -41. && Angle==Goal && Blocks(),
                  TEXT("Releasing a feathered door leaves it ajar"));
        Shot(TEXT("Crack"));
    }
    HoldKey(EKeys::RightMouseButton,101,103);
    if (Step==103) G->Expect(!Peeking(),TEXT("Ajar leaf does not teleport the viewpoint"));
    HoldKey(EKeys::E,106,126);
    if (Step>=110 && Step<120) MouseSample=-4;
    if (Step==129) G->Expect(Released() && Angle< -10 && Angle> -20 && Angle==Goal,
                            TEXT("A reverse drag closes partway without auto-latching"));
    HoldKey(EKeys::E,135,135);
    if (Step==153) G->Expect(Angle==0 && ClosedSight(),TEXT("Tap E to latch from a gap"));
    HoldKey(EKeys::E,160,160);
    if (Step==201)
    {
        G->Expect(!Blocks() && Angle< -85. && !ClosedSight() && !Crosses(),TEXT("Full swing away clears the nav lane"));
        Shot(TEXT("Open"));
        G->Place(Origin+FVector(0,-125,98),90);
        G->Player->SetControlRotation({-12,90,0});
    }
    HoldKey(EKeys::E,206,206);
    if (Step==215)
    {
        G->Expect(Angle< -53. && Goal==Angle,TEXT("A shoulder in the swing path stops the leaf"));
        G->Place(Origin+FVector(0,-181,98),90);
        G->Player->SetControlRotation({-12,90,0});
    }
    HoldKey(EKeys::E,221,221);
    if (Step==257) G->Expect(Blocks() && Angle==0,TEXT("Pump side closes a fully open door"));
    HoldKey(EKeys::RightMouseButton,258,278);
    if (Step==273)
    {
        G->Expect(Peeking() && Scope->GetActorLocation().Y>Origin.Y && Scope->GetActorForwardVector().Y>.92,
                  TEXT("Reverse keyhole points into the test hall"));
        Shot(TEXT("Reverse"),true);
    }
    HoldKey(EKeys::B,286,286);
    if (Step==290)
    {
        G->Expect(!Barred() && Destination==0,TEXT("Cart cannot be moved from the wrong side"));
        G->Place(Origin+FVector(0,-125,98),90);
        G->Player->SetControlRotation({-12,90,0});
    }
    HoldKey(EKeys::E,294,294);
    if (Step==334)
    {
        G->Expect(!Blocks() && Angle>85. && !ClosedSight(),TEXT("Pump side opens away from the player"));
        Jump();
    }
    HoldKey(EKeys::B,348,348);
    if (Step==375)
    {
        G->Expect(Slide>.4 && Slide<.8 && !Barred(),TEXT("Wheeled cabinet visibly rolls across the entrance"));
        Shot(TEXT("Rolling"));
    }
    HoldKey(EKeys::E,405,405);
    if (Step==409)
    {
        G->Expect(Barred() && !Busy() && Angle==0 && Goal==0 && Cart->GetActorEnableCollision() &&
                  FMath::Abs(Cart->GetActorLocation().X-Origin.X)<1.,TEXT("Cabinet physically bars the leaf"));
        OpenForPatrol(FVector2D(Origin)-FVector2D(0,120));
        G->Expect(Goal==0,TEXT("A peaceful patrol cannot bypass a barricade"));
        Shot(TEXT("Barricade"));
    }
    HoldKey(EKeys::B,416,416);
    if (Step==473)
    {
        G->Expect(!Barred() && Slide==0 && Cart->GetActorLocation().X>Origin.X+140,
                  TEXT("Slide the cart back to its parking spot"));
        Jump(true);
    }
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
    if (Step==715) G->FinishTest();
}
#endif
