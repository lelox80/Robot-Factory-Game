#include "FactoryOpening.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

// Limit the cost of the volume for this world only. Respect explicit launch options.
void FFactoryOpening::ConfigureFog()
{
    if (!FApp::CanEverRender()) return;
    auto& M=IConsoleManager::Get();
    auto* Pixel=M.FindConsoleVariable(TEXT("r.VolumetricFog.GridPixelSize"));
    auto* Steps=M.FindConsoleVariable(TEXT("r.VolumetricFog.GridSizeZ"));
    if (!Pixel || !Steps) return;
    const FName Tag("FactoryOpeningFog");
    Pixel->Set(FMath::Max(8,Pixel->GetInt()),ECVF_SetByGameOverride,Tag);
    Steps->Set(FMath::Min(96,Steps->GetInt()),ECVF_SetByGameOverride,Tag);
    // A close pressure release would be culled by the engine's ten-metre default.
    if (auto* Local=M.FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance")))
        Local->Set(FMath::Min(35.f,Local->GetFloat()),ECVF_SetByGameOverride,Tag);
    FogOverride=true;
    UE_LOG(LogTemp,Display,TEXT("Opening fog grid: %d px x %d slices"),Pixel->GetInt(),Steps->GetInt());
}

FFactoryOpening::~FFactoryOpening()
{
    if (FogOverride)
        IConsoleManager::Get().UnsetAllConsoleVariablesWithTag(TEXT("FactoryOpeningFog"),ECVF_SetByGameOverride);
}

bool FFactoryOpening::StrikeRail(AActor* HitActor)
{
    if (HitActor!=Part("RailHit") || Drop>=0 || RailDown) return false;
    Drop=0.;
    RailBlocks=false;
    Part("RailHit")->GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    UGameplayStatics::PlaySoundAtLocation(World,Sounds.FindRef("Rattle"),Pos("Latch"),.87f);
    return true;
}

void FFactoryOpening::MoveHardware()
{
    if (Lid!=LastLid)
    {
        LastLid=Lid;
        const FQuat Swing=FRotator(0,148.*Factory::Smooth(Lid),0).Quaternion();
        const FVector Hinge=Pos("CoverHinge");
        for (FName Key : {FName("FuseCover"),FName("CoverGrip"),FName("CoverPlate"),FName("Bolt0"),FName("Bolt1"),FName("Bolt2")})
        {
            const auto& Home=Base.FindChecked(Key);
            Part(Key)->SetActorLocationAndRotation(Hinge+Swing.RotateVector(Home.GetLocation()-Hinge),
                                                   Swing*Home.GetRotation());
        }
    }
    if (!RailBlocks && (Drop<0 || (RailDown && (Feet()-Pos("RailHit")).Size2D()>110)))
    {
        Part("RailHit")->GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        RailBlocks=true;
    }
    if (LastDrop==Drop) return;
    LastDrop=Drop;
    const double T=FMath::Max(0.,Drop);
    const double Dist=Pos("SlideRail").Z-Pos("Climb0").Z-4.;
    const double Z=-Dist*FMath::Square(FMath::Min(1.,T/.84))+
                   7.*FMath::Sin(UE_DOUBLE_PI*Factory::Smooth(T,.84,1.));
    for (FName Key : {FName("SlideRail"),FName("Latch"),FName("RailHit"),FName("Shoe0"),FName("Shoe1"),FName("Brake")})
        Move(Key,Pos(Key)+FVector(0,0,Z));
}

bool FFactoryOpening::AtLadder(int Index) const
{
    if (!RailDown || Movement->IsFalling()) return false;
    const auto& Stand=Base.FindChecked(Factory::Indexed(TEXT("Climb"),Index));
    const FVector Offset=Stand.InverseTransformPositionNoScale(Feet());
    // Board from the approach side. Looking up at the rungs is allowed.
    return FMath::Abs(Offset.Z)<36 && FMath::Abs(Offset.Y)<102 && Offset.X>=-142 &&
           Offset.X<54 && (Forward|Stand.GetRotation().GetForwardVector())>-.15;
}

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
    if (SwingDoor>=1. && !Cabinet && Feet().X<Pos("Personnel").X && Facing("FuseCover",197,.58))
    {
        if (Press)
        {
            Cabinet=true;
            Sound("Latch",.5f);
            Sound("Rattle",.18f,.76f);
        }
        return TEXT("E   Open fuse box");
    }
    if (Lid>=1 && !Powered && Feet().X<Pos("Personnel").X && Facing("BreakerHandle",191,.60))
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
    if (!Unbraced && Feet().X<Pos("Brace").X-25 && Near("Brace",214) &&
        ((Pos("Brace")+FVector(0,0,81)-Eye).GetSafeNormal()|Forward)>.53)
    {
        if (Work("Brace",.56))
        {
            Unbraced=true;
            Sound("Skid",.48f,.72f);
            Sound("Rattle",.34f,.78f);
        }
        return TEXT("E   Hold to drag crate");
    }
    if (Unpin>=1 && !Pushed && Feet().X<Pos("Obstruction").X-25 && Near("Obstruction",223) &&
        ((Pos("Obstruction")+FVector(0,0,108)-Eye).GetSafeNormal()|Forward)>.61)
    {
        if (Work("Obstruction",.78))
        {
            Pushed=true;
            Sound("Wheels",.58f);
            Sound("Skid",.28f,.86f);
        }
        return TEXT("E   Hold to clear barricade");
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
    Hide("Aim",true); // Draw the small sight in viewport space, even with camera offsets.
    Hide("Hint",true);
    // Let the reader speak for itself. Keep the fallback for a player facing the shutter.
    const bool ReadingPanel=Hint==TEXT("No power") && Facing("DoorPanel",185,.8);
    HUD.Draw(ReadingPanel ? FString() : Hint,Hold,LastReserve/SprintCapacity,Health,Dt,Suppressed,ReadingSlip,
             Dead<=0 && !Hideouts.bHidden && Hideouts.Transition<0 && !Worker.Rig.Third);
}
