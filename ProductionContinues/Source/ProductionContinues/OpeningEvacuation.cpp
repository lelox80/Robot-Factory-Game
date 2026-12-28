#include "FactoryOpening.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundAttenuation.h"

using namespace Factory;

void FFactoryOpening::UpdateStaffRoom(double Dt)
{
    const bool Live=Powered && !RadioMuted && !Fallen && Sounds.Contains("Radio");
    if (Part("TuningLamp")->IsHidden()==Live) Hide("TuningLamp",!Live);
    const double Range=FVector::Distance(Pos("Radio"),Eye);
    if (!Live || Range>1750.)
    {
        if (Radio.IsValid()) { Radio->Stop(); Radio.Reset(); }
        return;
    }
    if (!Radio.IsValid() && Range<1500.)
    {
        auto* RangeSettings=NewObject<USoundAttenuation>(World);
        auto& A=RangeSettings->Attenuation;
        A.bSpatialize=true;
        A.AttenuationShapeExtents=FVector(155,0,0);
        A.FalloffDistance=1440;
        // Nearby broadcasts never restart at the downbeat when leaving the room.
        USoundBase* Song=Sounds.FindRef("Radio");
        Radio=UGameplayStatics::SpawnSoundAtLocation(World,Song,Pos("Radio"),
            FRotator::ZeroRotator,.001f,1.f,float(Wrap(Time,Song->Duration)),RangeSettings);
    }
    if (Radio.IsValid())
    {
        const double OpenDoor=Smooth(Door,.16,.76);
        const double InRoom=Smooth(Feet().X,Pos("Outside").X,Pos("Personnel").X+125.);
        const float Transmission=float(OpenDoor*(.14+.86*InRoom));
        Radio->SetVolumeMultiplier(FMath::FInterpTo(Radio->VolumeMultiplier,.001f+.36f*Transmission,float(Dt),7.f));
        Radio->SetLowPassFilterEnabled(Transmission<.98f);
        Radio->SetLowPassFilterFrequency(530.f+4900.f*Transmission);
    }
}

void FFactoryOpening::Runoff()
{
    if (!FApp::CanEverRender()) return;
    for (int I=0;I<3;++I)
    {
        const FVector Lip=Pos(Indexed(TEXT("Runoff"),I));
        const double Height=Lip.Z-2.2;
        const bool NearLip=!Fallen && FVector::DistSquared(Eye,Lip)<1650.*1650.;
        for (int J=0;J<6;++J)
        {
            const FName Key=Indexed(TEXT("Rill"),I*6+J);
            // Intermittent drips in short packets. The gap between packets is longer
            // on the broken vent, where the corner of the gutter only just drips.
            const double T=Wrap(Time*(1.+.037*I)+.75*I-.108*J,1.68+.37*I);
            const double FallenCm=92.*T+490.*T*T;
            const bool Show=NearLip && FallenCm>7. && FallenCm<Height-7.;
            if (Part(Key)->IsHidden()==Show) Hide(Key,!Show);
            if (Show) Move(Key,Lip+FVector(-8.*T+.93*FMath::Sin(2.4*J),1.2*FMath::Sin(J+Time*.81),-FallenCm));
        }
    }
}

#if !UE_BUILD_SHIPPING
void FFactoryOpening::TransferTest(int Frame,bool Wait)
{
    if (Frame==5) { JumpTo(5); bLethal=true; bPeaceful=false; }
    if (Frame==10) Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());
    if (Frame==16) Pressed.Add(EKeys::LeftMouseButton);
    if (Frame<=16) return;
    const FVector Centre=(Pos("TransferL")+Pos("TransferR"))*.5;
    const FVector P=Feet();
    const double Radius=Pawn->GetSimpleCollisionRadius();
    const double Half=Pawn->GetSimpleCollisionHalfHeight();
    const double Range=FVector::Dist2D(P,Units[0].Position());
    if (Transfer && !ClearFrame)
    {
        const FVector Gate(Centre.X,Centre.Y,Pos("Start5").Z+Half+3.);
        const FVector X(95.,0.,0.);
        if (!World->SweepTestByChannel(Gate-X,Gate+X,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Half),FCollisionQueryParams(NAME_None,false,Pawn)))
        {
            ClearFrame=Frame;
            UE_LOG(LogTemp,Display,TEXT("Transfer clearance: %.2f s after click, capsule %.1f cm, enemy %.2f m"),
                   (Frame-16)/45.,2.*Radius,Range*.01);
            Expect(Frame>=239 && Frame<=243 && Awake && Health==100,TEXT("Gate clears a real player capsule after five seconds"));
        }
    }
    const bool Hesitate=FParse::Param(FCommandLine::Get(),TEXT("OpeningHesitate"));
    if (!InsideFrame && P.X>=Pos("FireStand").X-28.)
    {
        InsideFrame=Frame;
        UE_LOG(LogTemp,Display,TEXT("Inside fire lobby after %.2f s, enemy %.2f m behind"),(Frame-16)/45.,Range*.01);
        Expect(!Safe && !Sealing && Checkpoint==5 && Seal==0. && Interlock==0. && Health==100,
               TEXT("Passing the stair threshold gives no automatic safety"));
    }
    if (Hesitate && InsideFrame && (Frame-InsideFrame)%45==0)
        UE_LOG(LogTemp,Display,TEXT("Lobby pursuit %.2f s at %s distance %.2f m chase %d"),
            (Frame-InsideFrame)/45.,*Units[0].Position().ToString(),Range*.01,int(Units[0].IsChasing()));
    if (InsideFrame)
    {
        Player->SetControlRotation((Pos("FireSwitch")-Eye).Rotation());
        if (!Hesitate && Frame==InsideFrame+12) Pressed.Add(EKeys::E);
        if (!Hesitate && Frame==InsideFrame+25)
            Expect(Sealing && Seal>0. && Seal<1. && !Safe && Checkpoint==5 && Interlock==0.,
                   TEXT("Interior switch closes shutter before safety"));
    }
    else if (Frame>=52 && Transfer && !Safe)
    {
        if (!Leg && FVector::Dist2D(P,Pos("Route0_2"))<24) ++Leg;
        const FName Route=Indexed(TEXT("Route0_"),FMath::Min(2+Leg,7));
        if (!Base.Contains(Route))
        {
            Expect(false,*FString::Printf(TEXT("Missing escape waypoint %s"),*Route.ToString()));
            FinishTest();
            return;
        }
        FVector Goal=Pos(Route);
        if (Leg && P.X>=Goal.X-25.) ++Leg;
        if (Leg>=6) Goal=Pos("FireStand");
        if (!Wait || !Leg)
        {
            FVector Dir=(Goal-P).GetSafeNormal2D();
            Player->SetControlRotation(Dir.Rotation());
            Pawn->AddMovementInput(Dir,1.f);
            if (Leg>0 && ClearFrame) Held.Add(EKeys::LeftShift);
        }
    }
    if (!CrossFrame && P.X>Centre.X+Radius+12.)
    {
        CrossFrame=Frame;
        UE_LOG(LogTemp,Display,TEXT("Transfer crossed %.2f s after click, pursuing unit %.2f m behind, HP %d"),
            (Frame-16)/45.,Range*.01,Health);
        Expect(ClearFrame && Range>85. && Range<1100. && Health==100 && bLethal && Units[0].IsChasing(),TEXT("Cross the gap with a live pursuer"));
    }
    if ((Safe && Interlock==1.) || Health<100 || Frame>=1100)
    {
        UE_LOG(LogTemp,Display,TEXT("Transfer result %.2f s after click, HP %d, position %s"),
               (Frame-16)/45.,Health,*P.ToString());
        if (Wait) Expect(ClearFrame && Health==64 && Frame>ClearFrame && Frame-ClearFrame<101 && !CrossFrame,
                         TEXT("Waiting at the exit costs a hit after the gate clears"));
        else if (Hesitate)
        {
            Expect(InsideFrame && Health==64 && P.X>Pos("FireDoor").X && !Safe && Checkpoint==5 && bLethal,
                   TEXT("Waiting inside the lobby allows a real strike"));
            Action("retry");
            Expect(!Safe && !Sealing && !Awake && Seal==0. && Checkpoint==5 && Health==100 && !Transfer,
                   TEXT("Retry after hesitating restores the transfer desk"));
        }
        else
        {
            Expect(InsideFrame && Safe && Health==100 && CrossFrame && bLethal && Seal==1. && Checkpoint==6 &&
                   Part("FireDoor")->GetActorLocation().Equals(Pos("FireDoor"),.1) && Interlock==1.,
                   TEXT("Inside button locks out the pursuer and releases the exit"));
            Action("retry");
            Expect(Safe && Checkpoint==6 && Seal==1. && Interlock==1. && !Units[0].IsChasing(),
                   TEXT("Retry in Dispatch Control keeps stair isolated"));
        }
        FinishTest();
    }
}
#endif
