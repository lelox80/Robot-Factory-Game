#include "FactoryOpening.h"

using namespace Factory;

// Hinges and the sprung handle are real parent transforms. Their attached
// leaves, collision and trim travel together, including on a checkpoint reset.
void FFactoryOpening::MoveAccess()
{
    if (SwingDoor!=LastSwing)
    {
        Part("FuseHinge")->SetActorRotation(FRotator(0,-100.*Smooth(SwingDoor),0));
        LastSwing=SwingDoor;
    }
    const double Pull=LeverTime<0 ? 0. : Smooth(LeverTime,0.,.16)*(1.-Smooth(LeverTime,.33,.62));
    if (Pull!=LastLever)
    {
        Part("InnerPivot")->SetActorRotation(FRotator(0,0,-38.*Pull));
        LastLever=Pull;
    }
    const FVector Button=Pos("FireSwitch")-FVector(Sealing ? 3.8 : 0.,0,0);
    if (!Part("FireSwitch")->GetActorLocation().Equals(Button,.001)) Move("FireSwitch",Button);
    const FVector Gate=Pos("Interlock")+FVector(0,0,368.*Smooth(Interlock));
    if (!Part("Interlock")->GetActorLocation().Equals(Gate,.001)) Move("Interlock",Gate);
}

FString FFactoryOpening::DoorAction(bool Press)
{
    const FVector P=Feet();
    const FVector Room=Pos("FuseRoom");
    if (!AnnexOpen && P.Y>Room.Y && Near("FuseRoom",215) &&
        ((Room+FVector(0,0,135)-Eye).GetSafeNormal()|Forward)>.60)
    {
        if (Press)
        {
            AnnexOpen=true;
            Sound("Latch",.55f,.81f);
            Atmosphere("FuseHinge","Slide",.22f,.69f);
        }
        return TEXT("E   Open electrical room");
    }
    if (Entry && !Fallen && (Facing("InnerPivot",195,.77) || Facing("InnerDoor",195,.65)))
    {
        if (Press && LeverTime<0.)
        {
            LeverTime=0;
            Sound("Latch",.34f,.93f);
        }
        return LeverTime<0 ? TEXT("E   Try door") : TEXT("");
    }
    if (!Awake || Safe || Sealing) return {};
    const double DoorX=Pos("FireDoor").X;
    if (P.X>DoorX+Pawn->GetSimpleCollisionRadius()+12. && Facing("FireSwitch",250,.55))
    {
        if (Press)
        {
            if (Units[0].Position().X>=DoorX-48.)
            {
                Sound("Fault",.34f,.76f);
                Notice(TEXT("Doorway obstructed"),1.1);
                return Message;
            }
            Sealing=true;
            Sound("Relay",.68f);
            Atmosphere("FireDoor","Slide",.84f,.77f);
        }
        return TEXT("E   Close fire door");
    }
    if (P.X>DoorX+45. && Near("Interlock",330)) return TEXT("Close the fire door");
    return {};
}

void FFactoryOpening::UpdateAccess(double Dt)
{
    if (AnnexOpen) SwingDoor=FMath::Min(1.,SwingDoor+Dt/.96);
    if (LeverTime>=0.)
    {
        const double Was=LeverTime;
        LeverTime+=Dt;
        if (Was<.16 && LeverTime>=.16) Atmosphere("InnerPivot","Rattle",.6f,.68f);
        if (LeverTime>=.62) { LeverTime=-1; Sound("Latch",.23f,1.14f); }
    }
    const FVector P=Feet();
    if (!Fallen && Checkpoint<2 && RailDown && Climbing<0 && FMath::Abs(P.Y-Pos("Start2").Y)<120.)
    {
        const FVector Lip=Pos("BreachLip");
        // The rounded capsule can perch on the last centimetres of flashing.
        // Once the centre clears the sill, let gravity take over. Keep the
        // player's forward speed and allow steering throughout the short fall.
        if (P.X>Lip.X+4. && P.X<Lip.X+Pawn->GetSimpleCollisionRadius()+8. &&
            P.Z>Lip.Z-43. && P.Z<Lip.Z+6. && Movement->IsMovingOnGround())
        {
            Movement->SetMovementMode(MOVE_Falling);
            Movement->Velocity.X=FMath::Max(115.,Movement->Velocity.X);
        }
        if (P.X>=Lip.X && FMath::Abs(P.Z-Pos("Start2").Z)<24. && Movement->IsMovingOnGround())
            Checkpoint=2;
    }
    if (Safe)
    {
        Interlock=FMath::Min(1.,Interlock+Dt/1.26);
        return;
    }
    if (!Sealing && Seal<=0.) return;

    // Contact strip reverses on a retreat or intrusion. A threshold crossing
    // never disables pursuit. The control-room exit releases only at full latch.
    const double DoorX=Pos("FireDoor").X;
    if (Sealing && (P.X<DoorX+Pawn->GetSimpleCollisionRadius()+11. ||
                    Units[0].Position().X>=DoorX-46.))
    {
        Sealing=false;
        Sound("Rattle",.56f,.76f);
        Notice(TEXT("Doorway obstructed"),1.1);
    }
    Seal=FMath::Clamp(Seal+Dt*(Sealing ? 1./1.04 : -2.6),0.,1.);
    if (Seal<1.) return;
    Sealing=false;
    Safe=true;
    Checkpoint=6;
    Units[0].Stop();
    Atmosphere("FireDoor","Latch",.86f,.69f);
    Atmosphere("Interlock","Hydraulics",.46f,.84f);
}

#if !UE_BUILD_SHIPPING
void FFactoryOpening::CheckAccess(int Frame)
{
    auto At=[this](FName Key,FVector Shift,FRotator Yaw){
        const FVector Origin=Pos(Key);
        Place(FVector(Origin.X,Origin.Y,0.)+Shift+FVector(0,0,StandingHalfHeight+4.),Yaw.Yaw);
        Player->SetControlRotation(Yaw);
    };
    auto Blocked=[this](FName Key,FVector Offset){
        return World->SweepTestByChannel(Pos(Key)-Offset,Pos(Key)+Offset,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Pawn->GetSimpleCollisionRadius(),StandingHalfHeight),
            FCollisionQueryParams(NAME_None,false,Pawn));
    };
    if ((Frame>=10 && Frame<30) || (Frame>=57 && Frame<85) ||
        (Frame>=120 && Frame<149) || (Frame>=175 && Frame<214)) Held.Add(EKeys::E);
    switch (Frame)
    {
    case 3: At("Brace",{-116,0,0},{-15,0,0});break;
    case 30: Expect(Hands.Planted() && Hands.Target()=="Brace",TEXT("Both hands grip the loose crate"));break;
    case 54: Expect(!Hands.Active() && !Unbraced && Unpin==0.,TEXT("Release crate before commitment"));break;
    case 87: Expect(Hands.Pushing() && Unpin>0,TEXT("Hands follow the moving crate"));break;
    case 116:
        Expect(!Hands.Active() && Unpin==1,TEXT("Hands leave crate before reaching cart"));
        At("Obstruction",{-145,0,0},{-14,0,0});break;
    case 149: Expect(Hands.Planted() && Hands.Target()=="Obstruction",TEXT("Both hands grip the cart"));break;
    case 171: Expect(!Hands.Active() && !Pushed && Push==0.,TEXT("Release cart and try again"));break;
    case 216: Expect(Hands.Pushing() && Push>0,TEXT("Hands move with cart after second attempt"));break;
    case 269:
        Expect(!Hands.Active() && Push==1 && SwingDoor==0. && Blocked("FuseLeaf",{0,84,0}),TEXT("Closed annex blocks capsule"));
        At("FuseRoom",{0,127,0},{0,-90,0});break;
    case 275: Pressed.Add(EKeys::E);break;
    case 288:
        Expect(AnnexOpen && SwingDoor>0 && SwingDoor<1 && Part("FuseLeaf")->GetActorLocation().Y<Pos("FuseLeaf").Y-5,
               TEXT("Annex door opens into the electrical room"));break;
    case 326:
        Expect(SwingDoor==1. && !Blocked("FuseLeaf",{0,84,0}),TEXT("Open annex clears capsule"));
        JumpTo(1);
        At("InnerPivot",{-84,-20,0},{-20,5,0});break;
    case 334: Pressed.Add(EKeys::E);break;
    case 345:
        Expect(Part("InnerHandle")->GetActorLocation().Z<Pos("InnerHandle").Z-5 &&
               Blocked("InnerPivot",{80,0,0}),TEXT("Blocked door handle depresses against latch"));break;
    case 371:
        Expect(LeverTime<0 && Part("InnerHandle")->GetActorLocation().Equals(Pos("InnerHandle"),.1),
               TEXT("Handle springs back"));JumpTo(5);ReleaseUnit();break;
    case 407: At("FireDoor",{-112,0,Pos("Start6").Z},{-13,45,0});break;
    case 411: Pressed.Add(EKeys::E);break;
    case 414:
        Expect(!Sealing && !Safe && Seal==0,TEXT("Stair side cannot actuate inside switch"));
        At("FireStand",{0,0,Pos("Start6").Z},{-10,134,0});break;
    case 422: Pressed.Add(EKeys::E);break;
    case 437:
        Expect(Sealing && Seal>0. && !Safe,TEXT("Seal in progress before retreat"));
        At("FireDoor",{0,0,Pos("Start6").Z},{0,0,0});break;
    case 459:
        Expect(!Sealing && !Safe && Seal==0 && !Blocked("FireDoor",{68,0,0}),
               TEXT("Retreat under the shutter reverses it"));
        At("FireStand",{0,0,Pos("Start6").Z},{-10,134,0});break;
    case 461: Field.PickUp(0);break;
    case 464: Pressed.Add(EKeys::E);break;
    case 476:
        Expect(Sealing && Checkpoint==5 && !Field.Busy(),TEXT("Re-arm after a retreat with a carried item"));Action("retry");break;
    case 479:
        Expect(!Sealing && !Safe && Seal==0 && Checkpoint==5 && !Awake && !Transfer,TEXT("Retry during seal resets both doors"));
        JumpTo(6);
        Expect(Blocked("FireDoor",{68,0,0}) && !Blocked("Interlock",{68,0,0}),TEXT("Closed stair and open outgoing passage"));
        JumpTo(0);
        Expect(!AnnexOpen && !SwingDoor && RadioMuted && Blocked("FuseLeaf",{0,84,0}) &&
               Part("InnerHandle")->GetActorLocation().Equals(Pos("InnerHandle"),.1),TEXT("Restart puts all hardware back"));
        FinishTest();break;
    }
}
#endif
