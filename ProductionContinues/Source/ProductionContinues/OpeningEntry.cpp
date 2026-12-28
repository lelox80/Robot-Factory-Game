#include "FactoryOpening.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

bool FFactoryOpening::Facing(FName Name,double Radius,double Cone) const
{
    const FVector Offset=Pos(Name)-Eye;
    if (!Near(Name,Radius) || FVector::DotProduct(Offset.GetSafeNormal(),Forward)<Cone) return false;
    FCollisionQueryParams Query(NAME_None,false,Pawn);
    Query.AddIgnoredActor(Part(Name));
    if (Name=="BreakerHandle") Query.AddIgnoredActor(Part("EntrancePower"));
    // Targets are mounted on cabinets. Stop short of the panel itself.
    return !World->LineTraceTestByChannel(Eye,Eye+Offset.GetClampedToMaxSize(FMath::Max(0.,Offset.Size()-32.)),
                                         ECC_Visibility,Query);
}

FString FFactoryOpening::Entrance(bool Press,double Dt)
{
    const bool Holding=Held.Contains(EKeys::E);
    auto Work=[&](FName Name,double Seconds)
    {
        if (Name!=HeldTask) Charge=0;
        HeldTask=Name;
        if (Holding && !Movement->IsFalling())
            Charge=FMath::Min(1.,Charge+Dt/Seconds);
        else Charge=FMath::Max(0.,Charge-Dt*3.);
        Hold=Charge;
        if (Charge<1.) return false;
        HeldTask=NAME_None;
        Charge=0;
        return true;
    };
    if (!Powered && Feet().X<Pos("Personnel").X && Facing("BreakerHandle",191,.60))
    {
        if (Work("BreakerHandle",.85))
        {
            Powered=true;
            Breaker=1.;
            Sound("Relay",.65f);
            Sound("Rattle",.23f,1.05f);
        }
        else Breaker=Charge;
        return TEXT("E   Hold to raise fuse");
    }
    if (!Pushed && Feet().X<Pos("Obstruction").X-25 && Near("Obstruction",223) &&
        ((Pos("Obstruction")+FVector(0,0,108)-Eye).GetSafeNormal()|Forward)>.61)
    {
        if (Work("Obstruction",.78))
        {
            Pushed=true;
            Sound("Wheels",.58f);
            Sound("Skid",.28f,.86f);
        }
        return TEXT("E   Hold to push cart");
    }
    if (!Entry && Feet().X<Pos("Personnel").X &&
        (Facing("DoorPanel",185,.48) || (Pushed && Near("Personnel",240) && Forward.X>.44)))
    {
        if (Press)
        {
            PanelTried=true;
            if (!Powered)
            {
                Sound("Latch",.31f,.8f);
                Notice(TEXT("No power"),1.7);
            }
            else if (Push<1.)
            {
                Sound("Rattle",.29f);
                Notice(TEXT("Track obstructed"),1.5);
            }
            else
            {
                Entry=true;
                Sound("Relay");
                Sound("Slide");
                NoticeUntil=0;
            }
        }
        if (Time<NoticeUntil) return Message;
        return Entry ? FString() : TEXT("E   Open shutter");
    }
    if (!Roof && Entry && Feet().X>Pos("RoofPower").X && Facing("RoofPower",205,.59))
    {
        if(Press)
        {
            Roof=true;
            Checkpoint=1;
            Sound("Latch",.67f,.8f);
            Sound("Rattle",.34f,.78f);
        }
        return TEXT("E   Slide latch");
    }
    return {};
}

void FFactoryOpening::ReleaseRecovery()
{
    Player->SetIgnoreMoveInput(false);
    Player->SetIgnoreLookInput(false);
    Movement->SetMovementMode(MOVE_Walking);
}

void FFactoryOpening::Recharge(double Dt)
{
    if (!Meter.IsValid() || Worker.Rig.Traverse.Active() || SprintCapacity<=0) return;
    void* Data=Meter->ContainerPtrToValuePtr<void>(Pawn);
    double Energy=Meter->GetFloatingPointPropertyValue(Data);
    const bool Running=CurrentGait()==Factory::EGait::Sprint && Pawn->GetVelocity().Size2D()>5;
    if (Running || Energy<LastReserve-.001) RestAt=Time+.28;
    // The pawn still owns expenditure. Supply a minimum recovery rate during rest.
    if (!Running && Time>=RestAt && Energy<SprintCapacity)
    {
        Energy=FMath::Clamp(FMath::Max(Energy,LastReserve+Dt*SprintCapacity/2.65),0.,SprintCapacity);
        Meter->SetFloatingPointPropertyValue(Data,Energy);
        if (Energy>=SprintCapacity && Recovering.IsValid())
            Recovering->SetPropertyValue_InContainer(Pawn,false);
    }
    LastReserve=Energy;
}

void FFactoryOpening::ShowHUD(const FString& Hint,double Dt,bool Suppressed)
{
    Hide("Aim",!Field.bHeld || Suppressed || Worker.Rig.Third);
    Hide("Hint",true);
    // Let the reader speak for itself. Keep the fallback for a player facing the shutter.
    const bool ReadingPanel=Hint==TEXT("No power") && Facing("DoorPanel",185,.8);
    HUD.Draw(ReadingPanel ? FString() : Hint,Hold,LastReserve/SprintCapacity,Health,Dt,Suppressed);
}
