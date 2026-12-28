#include "FactoryOpening.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Sound/SoundAttenuation.h"

using namespace Factory;

bool FFactoryOpening::SetupCab()
{
    if (!Require({"BayThreshold","DuckPoint","Cab0","CabControl","CabAuto","CabManual","TransferA","TransferB","DockCab","DockExit"}) ||
        !Crane.Setup(*this)) return false;
    InitialFlatBase=Movement->bUseFlatBaseForFloorChecks;
    InitialWalkOff=Movement->bCanWalkOffLedges;
    if (!FApp::CanEverRender()) return true;
    auto* Stand=Part("CabControl");
    auto* Plate=NewObject<UTextRenderComponent>(Stand);
    Plate->SetupAttachment(Stand->GetRootComponent());
    Plate->SetHorizontalAlignment(EHTA_Center);
    Plate->SetVerticalAlignment(EVRTA_TextCenter);
    Plate->SetWorldSize(9.4f);
    Plate->SetCastShadow(false);
    Plate->RegisterComponent();
    Plate->SetWorldScale3D(FVector::OneVector);
    Plate->SetWorldLocationAndRotation(Crane.Cab()+FVector(82,-89.1,131),FRotator(0,90,0));
    CabPlate=Plate;
    auto* Cab=Part("Cab0");
    auto* Light=NewObject<UPointLightComponent>(Cab);
    Light->SetupAttachment(Cab->GetRootComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetLightColor(FLinearColor(1.f,.56f,.29f));
    Light->SetIntensity(750.f);
    Light->SetAttenuationRadius(345.f);
    Light->RegisterComponent();
    Light->SetWorldLocation(Crane.Cab()+FVector(0,49,212));
    // A work lamp on the spreader marks both the hoist and the surface beneath it.
    auto* Head=Part("Grab0");
    auto* TaskLight=NewObject<UPointLightComponent>(Head);
    TaskLight->SetupAttachment(Head->GetRootComponent());
    TaskLight->SetMobility(EComponentMobility::Movable);
    TaskLight->SetCastShadows(false);
    TaskLight->SetLightColor(FLinearColor(1.f,.72f,.41f));
    TaskLight->SetIntensity(4600.f);
    TaskLight->SetAttenuationRadius(645.f);
    TaskLight->SetVolumetricScatteringIntensity(.14f);
    TaskLight->RegisterComponent();
    SpreaderLamp=TaskLight;
    TaskLight->SetWorldLocation(Crane.Hook()+FVector(0,51,195));
    // The operator sees the pool of light move, even in a full blackout.
    auto* LampHead=NewObject<USpotLightComponent>(Cab);
    LampHead->SetupAttachment(Cab->GetRootComponent());
    LampHead->SetMobility(EComponentMobility::Movable);
    LampHead->SetCastShadows(false);
    LampHead->SetInnerConeAngle(10.f);
    LampHead->SetOuterConeAngle(17.f);
    LampHead->SetLightColor(FLinearColor(.74f,.91f,1.f));
    LampHead->SetIntensity(44500.f);
    LampHead->SetVolumetricScatteringIntensity(.055f);
    Downlight=LampHead;
    LampHead->SetAttenuationRadius(2350.f);
    LampHead->RegisterComponent();
    LampHead->SetWorldLocationAndRotation(Crane.Cab()+FVector(-70,-125,70),FRotator(-79,-76,0));
    SetCabLabel();
    return true;
}

void FFactoryOpening::SetCabLabel()
{
    if (!CabPlate.IsValid()) return;
    CabPlate->SetText(FText::FromString(Crane.Automatic()?TEXT("AUTONOMOUS"):TEXT("MANUAL")));
    CabPlate->SetTextRenderColor(Crane.Automatic()?FColor(255,178,65):FColor(130,250,195));
}

bool FFactoryOpening::InCab() const
{
    const FVector Offset=Feet()-Crane.Cab();
    return FMath::Abs(Offset.X)<150 && FMath::Abs(Offset.Y)<130 && FMath::Abs(Offset.Z)<11;
}

void FFactoryOpening::Pilot(bool Active)
{
    if (Driving==Active) return;
    Driving=Active;
    if (Downlight.IsValid()) Downlight->SetIntensity(Active?235000.f:44500.f);
    if (SpreaderLamp.IsValid()) SpreaderLamp->SetIntensity(Active?8800.f:4600.f);
    if (Active)
    {
        if (Field.bHeld) Field.PutBack();
        if (Worker.Rig.Third) Worker.Rig.Toggle();
        Crane.TakeOver();
        SetCabLabel();
        Sound("Relay",.75f,.89f);
        Pawn->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
        // Keep the worker's head free to follow the brake, load and rails.
        Place(Crane.Cab()+FVector(-25,7,StandingHalfHeight+2.2),-90);
        const FVector ViewTarget=Crane.Hook()+FVector(0,0,45);
        Player->SetControlRotation((ViewTarget-Crane.Cab()-FVector(-25,7,164)).Rotation());
        Movement->DisableMovement();
        Player->SetIgnoreMoveInput(true);
        NextBrake=Time+.5;
    }
    else
    {
        Player->SetIgnoreMoveInput(false);
        Movement->SetMovementMode(MOVE_Walking);
        Sound("Latch",.5f,.92f);
    }
}

void FFactoryOpening::ResetCab(bool Intake)
{
    Pilot(false);
    MotorCue(false);
    AwaitIntake=Intake;
    Crane.Reset(Intake);
    SetCabLabel();
    NextBrake=NextRattle=NextStrike=NextHoist=0;
    InMotion=false;
    HUD.CraneReadout({});
}

void FFactoryOpening::MotorCue(bool Started)
{
    if (!Started)
    {
        if (Winch.IsValid()) Winch->FadeOut(.14f,0.f);
        Winch.Reset();
        return;
    }
    if (!Sounds.Contains("Hoist") || (Winch.IsValid() && Winch->IsPlaying())) return;
    auto* Range=NewObject<USoundAttenuation>(World);
    Range->Attenuation.bSpatialize=true;
    Range->Attenuation.AttenuationShapeExtents=FVector(1250,0,0);
    Range->Attenuation.FalloffDistance=4100;
    Winch=UGameplayStatics::SpawnSoundAtLocation(World,Sounds["Hoist"],Crane.Cab()+FVector(0,-390,240),
        FRotator::ZeroRotator,.54f,1.f,0.f,Range);
    // A listener can still be on the previous floor on the checkpoint frame.
    // Retry an inaudible start promptly. A live motor never starts twice.
    NextHoist=Time+.28;
}

void FFactoryOpening::BridgeImpact(const FVector& Before,const FVector& After)
{
    if (Time<NextStrike || Driving || HasDied() || !Dark || Clear) return;
    const FVector P=Feet();
    const double Top=P.Z+Pawn->GetSimpleCollisionHalfHeight()*2.;
    if (Top<1840 || P.Z>2030 || P.Y<-1280 || P.Y>2880) return;
    const double Min=FMath::Min(Before.X,After.X), Max=FMath::Max(Before.X,After.X);
    const double Radius=Pawn->GetSimpleCollisionRadius();
    // Two 98 cm lower flanges, not a solid block spanning the trolley opening.
    const auto Strikes=[&](double Side){
        return P.X+Radius>=Min+Side-49. && P.X-Radius<=Max+Side+49.;
    };
    if (FMath::Abs(Before.X-After.X)<.01 || (!Strikes(-182.) && !Strikes(182.))) return;
    NextStrike=Time+2.5;
    ++BeamHits;
    if (Worker.Rig.Traverse.Active()) Worker.Rig.Traverse.Stop(*this,true);
    const double Sign=After.X>Before.X?1.:-1.;
    Sound("Crack",.86f,.79f);
    // The diagonal brace sweeps a standing worker sideways off the narrow crown.
    Pawn->LaunchCharacter(FVector(320*Sign,-845,345),true,true);
    if (bLethal) Hurt(18);
}

void FFactoryOpening::UpdateCab(double Dt)
{
    HUD.CraneReadout({});
    if (HasDied()) return;
    if (!Safe) return;
    if (AwaitIntake)
    {
        // The seal can be closed long before the player leaves control.
        // Do not spend the first lift behind the wall, or repeat it on retreat.
        if (Feet().X<Pos("BayThreshold").X) return;
        AwaitIntake=false;
    }
    const bool Inside=InCab();
    if (Inside && !Driving && !Movement->IsFalling() && !Worker.Rig.Traverse.Active() && Hit(EKeys::E))
    {
        Pilot(true);
        Pressed.Remove(EKeys::E);
    }
    else if (Driving && Hit(EKeys::E))
    {
        Pilot(false);
        Pressed.Remove(EKeys::SpaceBar);
        Pressed.Remove(EKeys::LeftMouseButton);
        Pressed.Remove(EKeys::E);
    }
    const auto Key=[this](FKey K){return Held.Contains(K) || Player->IsInputKeyDown(K);};
    FVector Request=FVector::ZeroVector;
    const bool Grip=Driving && Hit(EKeys::LeftMouseButton);
    if (Driving)
    {
        Request=FVector(int(Key(EKeys::D))-int(Key(EKeys::A)),int(Key(EKeys::S))-int(Key(EKeys::W)),
                        int(Key(EKeys::SpaceBar))-int(Key(EKeys::LeftControl)||Key(EKeys::RightControl)));
        if (Key(EKeys::LeftShift)||Key(EKeys::RightShift)) Request*=.28;
        Pressed.Remove(EKeys::SpaceBar);
    }
    const FVector Before=Crane.Cab();
    const bool Secured=Crane.Clear();
    const FName LastLoad=Crane.Load();
    const double LastZ=Crane.Hook().Z;
    Crane.Update(Dt,Request,Grip);
    const FVector Now=Crane.Cab();
    if (Driving)
    {
        Pawn->SetActorLocation(Now+FVector(-25,7,StandingHalfHeight+2.2),false,nullptr,ETeleportType::TeleportPhysics);
        Movement->StopMovementImmediately();
        NoiseRadius=0;
    }
    // A free passenger uses the movable Cab0 as a normal CharacterMovement base.
    // Never add a second copy of the cab delta to a walking or jumping pawn.
    if (!Driving && !Movement->IsFalling() && Near("Start8",155) && Checkpoint==7)
        Checkpoint=8;
    BridgeImpact(Before,Now);
    if (Dead>0) return;
    const auto Bang=[this](FName Name,FVector At,float V,float Rate){
        if (auto* S=Sounds.FindRef(Name)) UGameplayStatics::PlaySoundAtLocation(World,S,At,V,Rate);
    };
    const bool Moving=FVector::DistSquared(Now,Before)>.001 || FMath::Abs(LastZ-Crane.Hook().Z)>.01;
    if (Moving)
    {
        if (Time>=NextHoist && Sounds.Contains("Hoist") && (!InMotion || !Winch.IsValid() || !Winch->IsPlaying())) MotorCue(true);
        if (Winch.IsValid()) Winch->SetWorldLocation(Now+FVector(0,-390,240));
        if (Time>NextRattle)
        {
            Bang("Rattle",Now+FVector(0,-120,190),.22f,.70f);
            NextRattle=Time+2.8;
        }
    }
    else if (InMotion)
    {
        MotorCue(false);
        NextHoist=Time+.23;
        if (Time>NextBrake)
        {
            if (Sounds.Contains("CraneBrake")) Bang("CraneBrake",Now+FVector(0,0,190),.38f,1.f);
            else Bang("Latch",Now+FVector(0,0,190),.33f,.71f);
            NextBrake=Time+.57;
        }
    }
    InMotion=Moving;
    if (LastLoad!=Crane.Load() || (!Secured && Crane.Clear()))
    {
        const FVector H=Crane.Hook();
        Bang("Chain",H,.86f,.83f);
        if (Driving) Sound("Relay",.42f,Crane.Load().IsNone()?.81f:1.13f);
        // A scheduled pickup is normal background machinery. Set-downs
        // and a manual latch can still draw patrols off their route.
        if (!Crane.Automatic() || Crane.Load().IsNone())
            for (int I=1;I<UE_ARRAY_COUNT(Units);++I) Units[I].HearImpact(H);
    }
    else if (Grip) Sound("Latch",.27f,.58f);
    if (!Secured && Crane.Clear() && !Driving)
    {
        Bang("Release",Crane.Hook(),.82f,.83f);
    }
    if (Driving)
    {
        const FVector D=Crane.TargetDelta();
        const FName Target=Crane.Target(),Load=Crane.Load();
        const bool Freight=!Load.IsNone() && Load!="CargoLift";
        const FVector Deck=FVector::DistSquared2D(Crane.Hook(),Pos("TransferA"))<
            FVector::DistSquared2D(Crane.Hook(),Pos("TransferB"))?Pos("TransferA"):Pos("TransferB");
        const FVector Offset=Freight?Deck-Crane.Hook():Crane.Clear()?Pos("DockCab")-Now:Pos("CargoLift")-Crane.Hook();
        FOperatingPanel Info;
        Info.Visible=true;
        Info.S4=Load=="CargoLift";
        Info.Freight=Freight;
        Info.Cargo=!Load.IsNone();
        Info.X=Offset.X*.01; Info.Y=Offset.Y*.01;
        Info.Height=Crane.Hook().Z*.01;
        Info.Locked=Crane.Clear();
        Info.NearLoad=Crane.Ready();
        Info.Blocked=Crane.Blocked();
        Info.Subject=Crane.Aligning()?TEXT("ALIGNING"):
            Info.S4 && !Crane.Clear()?TEXT("S4   /   OBSTRUCTED"):
            Info.Locked && !Freight && Offset.Size2D()<45. && Crane.Velocity().Size2D()<15.?TEXT("DOCKED"):
            Info.S4 && Info.Locked && !Crane.Ready()?TEXT("LOAD SUSPENDED"):
            Info.Cargo && Crane.Ready()?TEXT("READY TO SET DOWN"):
            Info.Cargo && D.IsNearlyZero()?TEXT("NO SUPPORT"):
            Info.Cargo?*FString::Printf(TEXT("LOWER   %.1f m"),FMath::Abs(D.Z)*.01):
            Info.Locked?TEXT("S4   /   CLEAR"):
            Crane.Ready()?(Target=="CargoLift"?TEXT("S4   /   GRIP"):TEXT("FREIGHT   /   GRIP")):
            D.Size2D()<105 && D.Z<0?*FString::Printf(TEXT("LOWER   %.1f m"),-D.Z*.01):
            TEXT("ALIGN OVER LOAD");
        HUD.CraneReadout(Info);
    }
}
