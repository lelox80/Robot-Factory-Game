#include "FactoryOpening.h"
#include "NightDust.h"
#include "Components/TextRenderComponent.h"
#include "Components/AudioComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#if !UE_BUILD_SHIPPING
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#endif

using namespace Factory;

bool FFactoryOpening::Setup()
{
    if (!Require({"Farewell","Radio","TuningLamp","OfficeTop","OfficeBase","OfficeView","OfficeStand",
                  "Obstruction","DoorPanel","BreakerHandle","EntrancePower","Personnel","BoothWindow","Latch","SlideRail","RailHit","Stone0",
                  "Brake","Shoe0","Shoe1","BreakSpill",
                  "FuseCover","CoverHinge","CoverGrip","CoverPlate","Bolt0","Bolt1","Bolt2","Snap","Brittle","DropZone","Leaf",
                  "FuseHinge","FuseLeaf","InnerPivot","InnerHandle","FireSwitch","FireStand","Interlock","RoofTurn","RoofCorner","Sill","Breach","BreachLip",
                  "Phone","BypassSwitch","Bypass","FireDoor","Refuge","InnerDoor","Brace","BraceEnd","FuseRoom",
                  "HoldControl","Vent","SealL","SealR","TransferL","TransferR","SealLStop","SealRStop",
                  "TransferLStop","TransferRStop","ControlStand","CheckApproach","CheckPorch","CheckCollect","CheckCast",
                  "Blackout","RightBlackout","CrawlIn3","Fuse","Hoist","CargoLift","Clear","Outside","Landing"}) ||
        !RequireSeries(TEXT("Rill"),18) || !RequireSeries(TEXT("Runoff"),3) ||
        !RequireSeries(TEXT("Steam"),10) || !RequireSeries(TEXT("Relay"),3) || !RequireSeries(TEXT("ShiftScreen"),3) ||
        !RequireSeries(TEXT("TransferScreen"),2) || !RequireSeries(TEXT("Barricade"),4) ||
        !RequireSeries(TEXT("Drops"),4) || !RequireSeries(TEXT("Spatter"),5) ||
        !RequireSeries(TEXT("Top"),2) || !RequireSeries(TEXT("Climb"),2) ||
        !RequireSeries(TEXT("Start"),9)) return false;

    for (const auto& Pair:Bindings()) Base.Add(Pair.Key,Pair.Value->GetActorTransform());
    if (!SetupCab()) return false;
    ResetCab(true);
    InstallCircuits();
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag("Grid") || It->ActorHasTag("GridTube")) Grid.Add(*It);
    for (int I=0;I<UE_ARRAY_COUNT(Units);++I)
    {
        const FName Guard=Indexed(TEXT("Guard"),GuardIds[I]);
        if (!Base.Contains(Guard)) return false;
        TArray<FVector> Path;
        for (int J=0;;++J)
        {
            FName Id(*FString::Printf(TEXT("Route%d_%d"),GuardIds[I],J));
            if (!Base.Contains(Id)) break;
            Path.Add(Pos(Id));
        }
        if (Path.Num()<2 || !Units[I].Setup(*this,Part(Guard),Path,I==0)) return false;
    }
    LoadSounds(TEXT("Arrival"),{"Drizzle","Relay","Call","Slide"});
    LoadSounds(TEXT("Arrival/Works"),{"Plant","Wheels"});
    LoadSounds(TEXT("Kits/ServiceAccess"),{"Rattle","Rung","Crack","Landing"});
    LoadSounds(TEXT("Kits/Stamping"),{"Chain","Release","Hydraulics","Pipe","Skid"});
    LoadSounds(TEXT("Hall"),{"Fault"});
    // Optional location recordings are kept outside the public kit.
    for (const TCHAR* Name : {TEXT("Rain"),TEXT("Blackout"),TEXT("Wake"),TEXT("Hoist"),TEXT("DispatchAir"),TEXT("Search"),TEXT("Lock")})
    {
        const FString Path=FString(TEXT("/Game/Kits/OpeningAudio/A_"))+Name;
        if (!FPackageName::DoesPackageExist(Path)) continue;
        // A broken local import must not fail the required game asset checks.
        USoundWave* Wave=LoadObject<USoundWave>(nullptr,*Path);
        const FName Key(Name);
        if (Wave && Wave->Duration>0 && Wave->bLooping==(Key=="Rain" || Key=="DispatchAir"))
        {
            LocalSounds.Emplace(Wave);
            Sounds.Add(Key,Wave);
        }
        else UE_LOG(LogTemp,Warning,TEXT("Skipping invalid opening audio %s"),Name);
    }
    UE_LOG(LogTemp,Display,TEXT("Opening audio: %d/7 local sounds, yard %s"),LocalSounds.Num(),
        Sounds.Contains("Rain")?TEXT("Rain"):TEXT("Drizzle"));
    for (const TCHAR* Name : {TEXT("ServoStep"),TEXT("StrikeDrive"),TEXT("CraneBrake"),TEXT("HighBay")})
    {
        const FString Path=FString(TEXT("/Game/Kits/OpeningAudio/A_"))+Name;
        if (!FPackageName::DoesPackageExist(Path)) continue;
        const FName Key(Name);
        if (auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
            Wave && Wave->Duration>0 && Wave->bLooping==(Key=="HighBay"))
        {
            LocalSounds.Emplace(Wave);
            Sounds.Add(Key,Wave);
        }
    }
    const TCHAR* Tune=TEXT("/Game/Kits/OpeningAudio/A_Radio");
    if (FPackageName::DoesPackageExist(Tune))
        if (auto* Wave=LoadObject<USoundWave>(nullptr,Tune); Wave && Wave->bLooping && Wave->Duration>0)
        {
            LocalSounds.Emplace(Wave);
            Sounds.Add("Radio",Wave);
        }
    if(Sounds.Contains("DispatchAir"))
        Air=UGameplayStatics::SpawnSound2D(World,Sounds["DispatchAir"],.001f);
    Rain=UGameplayStatics::SpawnSound2D(World,Sounds.Contains("Rain")?Sounds["Rain"]:Sounds["Drizzle"],.36f);
    Hum=UGameplayStatics::SpawnSound2D(World,Sounds["Plant"],.12f);
    Field.OnImpact=[this](FVector Impact,AActor* Struck){
        for (auto& Unit:Units) Unit.HearImpact(Impact);
        return StrikeRail(Struck);
    };
    Rows={
        {TEXT("Opening"),EKeys::Home,TEXT("Restart at the gate"),"Start0"},
        {TEXT("Opening"),EKeys::F2,TEXT("Staff entrance"),"Start1"},
        {TEXT("Opening"),EKeys::F3,TEXT("Upper bridge"),"Start2"},
        {TEXT("Opening"),EKeys::F4,TEXT("Old dispatch"),"Start3"},
        {TEXT("Opening"),EKeys::F5,TEXT("Unit storage"),"Start4"},
        {TEXT("Opening"),EKeys::F6,TEXT("Transfer terminal"),"Start5"},
        {TEXT("Opening"),EKeys::F7,TEXT("Dispatch control"),"Start6"},
        {TEXT("Opening"),EKeys::F8,TEXT("High bay gallery"),"Start7"},
        {TEXT("Opening"),EKeys::F9,TEXT("Crane catwalk"),"Start8"},
        {TEXT("Opening"),EKeys::F10,TEXT("Under-rack cover"),"CoverTest"},
        {TEXT("Opening"),EKeys::B,TEXT("Cabin controls"),"CabTest"},
        {TEXT("Opening"),EKeys::J,TEXT("Upper rack"),"RackTest"},
        {TEXT("Opening"),EKeys::R,TEXT("Retry checkpoint"),"retry"},
        {TEXT("Robot"),EKeys::P,TEXT("Peaceful"),"peaceful"},
        {TEXT("Robot"),EKeys::K,TEXT("Damage"),"lethal"},
        {TEXT("Graphics"),EKeys::Seven,TEXT("Fisheye"),"fisheye"},
        {TEXT("Graphics"),EKeys::Zero,TEXT("Volumetrics"),"lighting"}
    };
    InstallNightDust(World);
    Lamp.Setup(*this);
    Worker.Setup(*this);
    // Seconds. SetupVitals copies this to both live character fields after Setup.
    SprintCapacity=6.5;
    StandingHalfHeight=Pawn->GetSimpleCollisionHalfHeight();
    Hideouts.Setup(*this);
    ConfigureFog();
    HUD.Attach(World);
    auto* Panel=Part("DoorPanel");
    auto* Text=NewObject<UTextRenderComponent>(Panel);
    Text->SetupAttachment(Panel->GetRootComponent());
    Text->SetAbsolute(true,true,true);
    Text->SetWorldLocationAndRotation(Pos("DoorPanel")+Panel->GetActorForwardVector()*12.5,Panel->GetActorRotation());
    Text->SetHorizontalAlignment(EHTA_Center);
    Text->SetVerticalAlignment(EVRTA_TextCenter);
    Text->SetWorldSize(9.4f);
    Text->SetCastShadow(false);
    Text->RegisterComponent();
    PanelLabel=Text;
    Fixtures();
    Player->SetControlRotation(FRotator(9,4,0));
    return true;
}
bool FFactoryOpening::Near(FName Key,double Radius) const
{
    const FVector Offset=Feet()-Pos(Key);
    return Offset.SizeSquared2D()<Radius*Radius && FMath::Abs(Offset.Z)<210.;
}
void FFactoryOpening::Notice(const TCHAR* Line,double Duration)
{
    Message=Line;
    NoticeUntil=Time+Duration;
}
// Only a crawl with the worker's body under a solid service-run deck
// counts as cover. No global hiding state, lock-on or input restriction.
bool FFactoryOpening::UnderRack() const
{
    if (!Safe || CurrentGait()!=EGait::Crawl) return false;
    const FVector Body=Pawn->GetActorLocation();
    FHitResult Roof;
    if (!World->LineTraceSingleByChannel(Roof,Body,Feet()+FVector(0,0,115),ECC_Visibility,
                                         FCollisionQueryParams(NAME_None,false,Pawn))) return false;
    AActor* Cover=Roof.GetActor();
    if (!Cover || !Cover->ActorHasTag("CrawlCover")) return false;
    // The local X axis runs along the passage. Keep the lip exposed until
    // the centre is actually inside even when approaching in reverse.
    const FVector Along=Cover->GetActorForwardVector();
    const double Inset=20.;
    const FVector Edge=Body+Along*(((Body-Cover->GetActorLocation())|Along)>0 ? Inset : -Inset);
    FHitResult Lip;
    return World->LineTraceSingleByChannel(Lip,Edge,Edge+FVector(0,0,80),ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,Pawn)) && Lip.GetActor()==Cover;
}

void FFactoryOpening::GridPower(bool Power)
{
    for (const auto& It:Grid)
        if (auto* A=It.Get())
        {
            if (auto* C=A->FindComponentByClass<ULightComponent>()) C->SetVisibility(Power);
            else A->SetActorHiddenInGame(!Power);
        }
}
void FFactoryOpening::JumpTo(int N,bool Retry)
{
    ResetCab(N<8);
    if (Underscore.IsValid()) Underscore->Stop();
    Underscore.Reset();
    ScoreLevel=0;
    Hands.Reset();
    if (Recovery.Active()) { Recovery.Reset(*this); ReleaseRecovery(); }
    if (Hideouts.bHidden) Hideouts.Leave();
    if (Climbing>=0) Player->SetIgnoreMoveInput(false);
    Movement->SetMovementMode(MOVE_Walking);
    Worker.Rig.Traverse.Stop(*this,true);
    Climbing=-1;
    Dead=Warn=NoticeUntil=Progress=Rumble=0;
    Checkpoint=N;
    if (Winch.IsValid()) Winch->Stop();
    if (Wake.IsValid()) Wake->Stop();
    Trip=-10;
    // A checkpoint retry preserves the physical route the player took.
    // Deliberate F1 jumps still provide deterministic starting states.
    if (!Retry || N==0)
    {
        AnnexOpen=Unbraced=Cabinet=Entry=Pushed=Powered=PanelTried=N>=1;
        RailDown=N>=2;
    }
    else if (Drop>=0) RailDown=true;
    Unpin=Unbraced?1.:0.;
    Lid=Cabinet?1.:0.;
    BridgeCount=N>=3?3:0;
    Revealed=N>=5;
    Split=Revealed?1.:0.;
    VentTime=-1;
    TransferTime=0;
    ReadingSlip=false;
    if (!Retry || !N) RadioMuted=true;
    SwingDoor=AnnexOpen?1.:0.;
    LeverTime=-1;
    Sealing=false;
    Interlock=N>=6?1.:0.;
    if (Radio.IsValid()) { Radio->Stop(); Radio.Reset(); }
    Viewed=0;
    LookingAtScreen=false;
    for (int I=0;I<10;++I) Hide(Indexed(TEXT("Steam"),I),true);
    for (auto& V : Vapour) if (V.IsValid()) V->SetVisibility(false);
    Charge=0;
    HeldTask=NAME_None;
    Hold=-1;
    Push=Pushed?1.:0.;
    Breaker=Powered?1.:0.;
    LastReserve=SprintCapacity;
    RestAt=0;
    Drop=RailDown?1.:-1.;
    Fallen=OnBelt=N>=3;
    Open=N>=4;
    Awake=Safe=N>=6;
    Dark=N>=8;
    Movement->bUseFlatBaseForFloorChecks=Dark || InitialFlatBase;
    Movement->bCanWalkOffLedges=Dark || InitialWalkOff;
    Fuse=Clear=false;
    ReadPhone=N>=4;
    Door=Entry?1:0;
    Collapse=Fallen?1:0;
    Transfer=Safe;
    ExitTravel=Seal=Safe?1:0;
    Shutter=Open?1:0;
    Field.Reset(true);
    RestoreVitals();
    Worker.RefillSprint();
    if (N==3) Health=18;
    Lamp.Reset();
    for (auto& Unit:Units) Unit.Reset();
    if (Dark) for(int I=1;I<UE_ARRAY_COUNT(Units);++I) Units[I].Activate();
    GridPower(!Dark);
    Fixtures();
    const auto& Start=Base.FindChecked(Indexed(TEXT("Start"),N));
    Place(Start.GetLocation()+FVector(0,0,StandingHalfHeight+4),Start.Rotator().Yaw);
    Player->SetControlRotation(N==7 ? (Pos("IntakeLoad")+FVector(0,0,490)-Pawn->GetPawnViewLocation()).Rotation() : Start.Rotator());
    Pressed.Reset();
    bOpen=false;
    UE_LOG(LogTemp,Display,TEXT("Opening checkpoint %d"),N);
}
void FFactoryOpening::Action(FName Command)
{
    if (Worker.Action(Command)) return;
    if (Command=="retry") JumpTo(Checkpoint,true);
    if (Command=="CabTest") { JumpTo(8); Pilot(true); }
    if (Command=="CoverTest")
    {
        JumpTo(8);
        const auto& Start=Base.FindChecked("CrawlIn3");
        Place(Start.GetLocation()+FVector(0,0,StandingHalfHeight+2),Start.Rotator().Yaw);
        Player->SetControlRotation({-38.,Start.Rotator().Yaw,0.});
        Checkpoint=7;
    }
    if (Command=="RackTest")
    {
        JumpTo(8);
        Place(Pos("DuckPoint")+FVector(0,0,StandingHalfHeight+3),180.);
        Checkpoint=7;
    }
    for (int I=0;I<9;++I)
        if (Command==Indexed(TEXT("Start"),I)) JumpTo(I);
}
void FFactoryOpening::Fixtures()
{
    auto Travel=[this](FName Key,FVector Shift){
        auto* A=Part(Key);
        const FVector P=Pos(Key)+Shift;
        if(!A->GetActorLocation().Equals(P,.001)) Move(Key,P);
    };
    ApplyPower();
    Travel("HoldControl",FVector(VentTime>=0. ? 5.2*(1.-Smooth(VentTime,.18,.4)) : 0.,0,0));
    Travel("Brace",(Pos("BraceEnd")-Pos("Brace"))*Smooth(Unpin));
    const FVector Drift(0,280*Smooth(Push),0);
    Travel("Obstruction",Drift);
    for (FName Name:Barricade) Travel(Name,Drift);
    Travel("BreakerHandle",FVector(0,0,36*Smooth(Breaker)));
    MoveAccess();
    MoveHardware();
    const FName Status=Entry?"OPEN":Powered?"READY":PanelTried?"NO POWER":"OFF";
    if (Status!=DisplayState && PanelLabel.IsValid())
    {
        DisplayState=Status;
        PanelLabel->SetVisibility(Status!="OFF");
        PanelLabel->SetText(FText::FromString(Status.ToString().ToUpper()));
        PanelLabel->SetTextRenderColor(Powered?FColor(112,252,174):PanelTried?FColor(255,87,46):FColor(198,180,136));
    }
    Travel("Personnel",FVector(0,0,350*Smooth(Door)));
    Travel("Bypass",FVector(0,0,395*Smooth(Shutter)));
    int32 Track=0;
    for (FName Name: {FName("SealL"),FName("SealR"),FName("TransferL"),FName("TransferR")})
    {
        const double Fraction=Track<2 ? Split : ExitTravel;
        if (Track<2 ? LastSplit==Fraction : LastExitTravel==Fraction) { ++Track; continue; }
        const FVector Delta=(Pos(FName(*(Name.ToString()+TEXT("Stop"))))-Pos(Name))*Smooth(Fraction);
        Travel(Name,Delta);
        for (FName Trim:FreightTrim[Track++]) Travel(Trim,Delta);
    }
    LastSplit=Split;
    LastExitTravel=ExitTravel;
    Travel("FireDoor",FVector(0,0,370*(1-Smooth(Seal))));
    Part("Brittle")->SetActorEnableCollision(!Fallen);
    auto* Leaf=Part("Leaf");
    const auto Tilt=FRotator(-85*Smooth(Collapse),0,0);
    if (!Leaf->GetActorRotation().Equals(Tilt,.001)) Leaf->SetActorRotation(Tilt);
}
void FFactoryOpening::Atmosphere(FName At,FName Effect,float Volume,float Pitch)
{
    const FVector SoundPoint=Pos(At)+FVector(0,0,90);
    const double Range=FVector::Distance(SoundPoint,Eye);
    if(Range<2600)
        UGameplayStatics::PlaySoundAtLocation(World,Sounds.FindRef(Effect),SoundPoint,
            Volume*float(1-Smooth(Range,170,2600)),Pitch);
}
void FFactoryOpening::Environment(double Dt)
{
    const FVector P=Feet();
    // The booth window is beside the shutter. Finish the fade on the
    // interior side of the door so using the latch does not expose the yard mix.
    const FVector Threshold=Pos("FuseRoom");
    const double Roof=Smooth(Threshold.Y-P.Y,-32.,92.)*Smooth(P.X,2.*Threshold.X-30.,2.*Threshold.X+120.);
    const double Inside=FMath::Max(Roof,Smooth(P.X,Pos("Outside").X,Pos("Personnel").X+100.));
    WeatherMix+=(Inside-WeatherMix)*FMath::Min(1.,4*Dt);
    if (Rain.IsValid())
    {
        const float Enclosed=float(WeatherMix);
        Rain->SetVolumeMultiplier(.36f-.34f*Enclosed);
        // Steel walls screen out splashes while the roof still carries distant rain.
        Rain->SetLowPassFilterEnabled(Enclosed>.01f);
        Rain->SetLowPassFilterFrequency(900.f+18100.f*FMath::Square(1.f-Enclosed));
    }
    const double Dip=Smooth(Time-Trip,.68,2.4);
    if (Hum.IsValid()) Hum->SetVolumeMultiplier((Powered || BridgeCount || OnBelt)?Dip*(.08+.09*WeatherMix-(Dark&&!Fuse?.08:0)):.001);
    if (Air.IsValid())
        Air->SetVolumeMultiplier(FMath::Max(.001,.23*Smooth(P.X,Pos("Snap").X-550,Pos("Snap").X)*
                                 (1-Smooth(P.X,Pos("Bypass").X,Pos("Start4").X))));
    // Start only once the storage door reveals the ranks. Leave space for
    // the alarm, footsteps and the first second of the power cut.
    if (Sounds.Contains("HighBay"))
    {
        const double Target=!Revealed || Clear ? 0. : Safe ? .108*Dip : Awake ? .032 : .072;
        if (Target>0 && !Underscore.IsValid())
            Underscore=UGameplayStatics::SpawnSound2D(World,Sounds["HighBay"],.001f);
        ScoreLevel+=FMath::Clamp(Target-ScoreLevel,-.09*Dt,.032*Dt);
        if (Underscore.IsValid())
        {
            if (ScoreLevel<=.0001 && (!Revealed || Clear))
            {
                Underscore->Stop();
                Underscore.Reset();
            }
            else Underscore->SetVolumeMultiplier(FMath::Max(.001,ScoreLevel));
        }
    }
    // Keep the outside world alive through the booth window. The actual rain
    // volume ends at the edge of the porch, short of the personnel door.
    const bool Outside=P.X<Pos("Snap").X-1100 && Roof<.45;
    for(int I=0;I<4;++I)
    {
        const FName Key=Indexed(TEXT("Drops"),I);
        Hide(Key,!Outside);
        if (!Outside) continue;
        const double Fall=Wrap(Time*(690+I*73)+I*89,657.9);
        Move(Key,Pos(Key)+FVector(0,0,-Fall));
    }
    for(int I=0;I<5;++I) Hide(Indexed(TEXT("Spatter"),I),!Outside || int(Time*15)%5!=I);
    UpdateStaffRoom(Dt);
    Runoff();
    if (OnBelt && !Recovery.Active() && !Clear && Time>NextNoise)
    {
        NextNoise=Time+FMath::FRandRange(24.f,43.f);
        if (!ReadPhone && !Revealed) Atmosphere("Phone","Call",.36f,.84f);
        else if (!Transfer || Safe) Atmosphere(Dark?"Hoist":Awake?"Refuge":"TransferScreen0","Pipe",.37f,.71f);
    }
}
void FFactoryOpening::BeginClimb(int I)
{
    Footing=Pawn->GetActorLocation();
    Climbing=I;
    LastStep=0;
    Progress=0;
    Player->SetIgnoreMoveInput(true);
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Sound("Rung",.42f);
}
void FFactoryOpening::Climb(double Dt)
{
    const auto& End=Base.FindChecked(Indexed(TEXT("Top"),Climbing));
    const auto& Start=Base.FindChecked(Indexed(TEXT("Climb"),Climbing));
    const auto Half=FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+4);
    Progress=FMath::Min(1.,Progress+Dt/3.15);
    const double Rise=Smooth(Progress,.10,.86);
    FVector P=FMath::Lerp(Footing,Start.GetLocation()+Half,Smooth(Progress,0,.12));
    P.Z+=Rise*(End.GetLocation().Z-Start.GetLocation().Z);
    P=FMath::Lerp(P,End.GetLocation()+Half,Smooth(Progress,.82,1));
    Pawn->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
    if(int(Rise*8)>LastStep)
    {
        ++LastStep;
        Sound("Rung",.39f,LastStep%2?.88f:1.04f);
    }
    if (Progress>=1)
    {
        Movement->SetMovementMode(MOVE_Walking);
        Player->SetIgnoreMoveInput(false);
        Climbing=-1;
    }
}
FString FFactoryOpening::Use(bool Press,double Dt)
{
    if (FString Prompt=DoorAction(Press); !Prompt.IsEmpty()) return Prompt;
    if (!Entry)
    {
        FString Front=Entrance(Press,Dt);
        if (!Front.IsEmpty()) return Front;
    }
    for(int I=0;I<2;++I)
        if (AtLadder(I))
        {
            if (Press) BeginClimb(I);
            return TEXT("E   Climb");
        }
    if (Entry && !Fallen && Facing("Farewell",205,.969))
    {
        if (Press) ReadingSlip=true;
        return TEXT("E   Read note");
    }
    if (Entry && !Fallen && Sounds.Contains("Radio") && Facing("Radio",197,.964))
    {
        if (Press) { RadioMuted=!RadioMuted; Sound("Relay",.19f,1.31f); }
        return RadioMuted ? TEXT("E   Turn on radio") : TEXT("E   Turn off radio");
    }
    if (FString Screen=UseConsole(); LookingAtScreen) return Screen;
    if (!ReadPhone && Near("Phone"))
    {
        if (Press) { ReadPhone=true; Sound("Call",.39f); Notice(TEXT("S4 called. Go through Dispatch."),4.5); }
        return TEXT("E   Check the last call");
    }
    if (!Open && Near("BypassSwitch",233))
    {
        if (Press) { Open=true; Sound("Relay"); Sound("Slide",.37f); }
        return TEXT("E   Release conveyor bypass");
    }
    if (!Open && Near("Bypass",210) && Forward.X>.45)
    {
        if(Press) { Sound("Rattle",.4f); Notice(TEXT("Conveyor interlock"),1.7); }
        return Time<NoticeUntil ? Message : TEXT("E   Try shutter");
    }
    if (!Revealed && Facing("HoldControl",236,.54))
    {
        if (Press) RevealGate();
        return TEXT("E   Open storage doors");
    }
    if (!Transfer && Near("TransferL",236) && Forward.X>.6)
    {
        if (Press) Sound("Latch",.31f);
        return TEXT("Transfer interlock");
    }
    if (Dark && !Fuse && Near("Fuse",235))
    {
        if (Press) { Fuse=true; Sound("Relay"); GridPower(true); }
        return TEXT("E   Reset lighting breaker");
    }
    // Returning here on foot after a missed manual dismount must not strand the player.
    if (!Crane.Automatic() && !Crane.Clear() && Near("Start8",130) && !InCab() &&
        (FMath::Abs(Crane.Cab().X-Pos("Start8").X)>122. || FMath::Abs(Crane.Cab().Y-Pos("Cab0").Y)>45.))
    {
        if (Press) ResetCab();
        return TEXT("E   Reset crane and freight");
    }
    if (InCab() && !Movement->IsFalling())
        return Crane.Automatic()?TEXT("E   Take manual control"):TEXT("E   Use crane controls");
    return {};
}
void FFactoryOpening::Hurt(int Loss)
{
    if(Dead>0 || !bLethal) return;
    ChangeHealth(-Loss);
    Wound=1;
    if(Health>0) return;
    Worker.Rig.Traverse.Stop(*this,true);
    Dead=.001;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Sound("Fault",.74f);
}
void FFactoryOpening::Advance(double Dt)
{
    const FVector P=Feet();
    const auto Inc=[Dt](double& X,double Duration){X=FMath::Min(1.,X+Dt/Duration);};
    if (Unbraced) Inc(Unpin,.61);
    if (Pushed) Inc(Push,1.08);
    if (!Fallen && P.Z>Pos("Start2").Z-50. && P.X>=Pos("Personnel").X && BridgeCount<3)
    {
        const FName Next=Indexed(TEXT("Relay"),BridgeCount);
        if (P.X>=Pos(Next).X-690.)
        {
            ++BridgeCount;
            Atmosphere(Next,"Relay",.68f,.84f+.09f*BridgeCount);
        }
    }
    UpdateReveal(Dt);
    if (Cabinet) Inc(Lid,.49);
    if (Entry && Checkpoint==0 && P.X>Pos("Personnel").X+100) Checkpoint=1;
    if (Drop>=0 && !RailDown)
    {
        Inc(Drop,.95);
        if (Drop>=1.)
        {
            RailDown=true;
            UGameplayStatics::PlaySoundAtLocation(World,Sounds.FindRef("Rung"),Pos("Climb0"),.8f,.68f);
        }
    }
    if (Entry) Inc(Door,2.2);
    if (Open) Inc(Shutter,2.3);
    UpdateAccess(Dt);
    if (!Fallen && P.X>=Pos("Snap").X-40 && P.X<Pos("Snap").X+320)
    {
        Fallen=true;
        Sound("Crack",.92f);
        Movement->StopMovementImmediately();
        Movement->SetMovementMode(MOVE_Falling);
    }
    if(Fallen)
    {
        Inc(Collapse,.61);
        if(!OnBelt)
        {
            // Centre the fall over the dormant rollers without teleporting the camera.
            const FVector Offset=Pos("DropZone")-P;
            if(Offset.Z < -12)
            {
                Movement->Velocity.X=Offset.X*3.4;
                Movement->Velocity.Y=Offset.Y*3.4;
            }
            if(P.Z<Pos("Landing").Z+12 && !Movement->IsFalling())
            {
                OnBelt=true;
                Checkpoint=3;
                Sound("Landing",.94f);
                Health=18;
                Wound=0;
                NoticeUntil=0;
                NextNoise=Time+9.;
                Player->SetIgnoreMoveInput(true);
                Player->SetIgnoreLookInput(true);
                Movement->StopMovementImmediately();
                Movement->DisableMovement();
                Pressed.Remove(EKeys::L);
                Worker.Update(Dt,true,false);
                Worker.Animate(Dt,true);
                Recovery.Start(*this);
            }
        }
    }
    if (Open && !Transfer && Near("Start4",340)) Checkpoint=4;
    if (Safe && !Dark && Near("Start7",425)) Checkpoint=7;
    if (Safe && !Dark && P.X>Pos("Start7").X-430 &&
        (P.Z<Pos("Blackout").Z+145 || P.Y>=Pos("RightBlackout").Y))
    {
        Dark=true;
        // A round capsule can perch on the rail-less lip of the broken return stairs.
        Movement->bUseFlatBaseForFloorChecks=true;
        Movement->bCanWalkOffLedges=true;
        Checkpoint=7;
        GridPower(false);
        Trip=Time;
        if (Sounds.Contains("Blackout")) Sound("Blackout",.85f);
        else Sound("Fault",.52f,.74f);
        Rumble=Time+.85;
    }
    if (Rumble>0 && Time>=Rumble)
    {
        Rumble=0;
        for(int I=1;I<UE_ARRAY_COUNT(Units);++I) Units[I].Activate();
        Atmosphere("Blackout","Rattle",.45f,.68f);
    }
    if (!Clear && Crane.Clear() && Near("Clear",260))
    {
        Clear=true;
        for(auto& Unit:Units) Unit.Stop();
        NoticeUntil=0;
        Sound("Call",.3f,.83f);
    }
    Fixtures();
    if (P.Z < Pos("Outside").Z-400) JumpTo(Checkpoint,true);
}
void FFactoryOpening::Play(double Dt)
{
#if !UE_BUILD_SHIPPING
    static const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("OpeningShots"));
    if (Shots) Review();
    if (FParse::Param(FCommandLine::Get(),TEXT("CraneShots"))) CraneReview();
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningIntroShots"))) IntroReview();
#endif
    Hold=-1;
    LookingAtScreen=false;
    Environment(Dt);
    Lamp.Tick(Dt);
    if (Dead>0)
    {
        Dead+=Dt;
        Hide("Aim",true);
        ShowHUD(Dead>.65?TEXT("R   Retry checkpoint"):TEXT(""),Dt);
        if(Dead>.65 && Hit(EKeys::R)) JumpTo(Checkpoint,true);
        return;
    }
    if (bOpen)
    {
        if (Hands.Active()) { Hands.Reset(); Charge=0; HeldTask=NAME_None; }
        ShowHUD({},Dt,true);
        return;
    }
    if (Worker.Rig.Third || Hands.Active())
    {
        Eye=Camera->GetComponentLocation();
        View=Player->GetControlRotation();
        Forward=View.Vector();
    }
    Advance(Dt);
    UpdateCab(Dt);
    if (Dead>0) return;
    if (Driving)
    {
        Worker.Update(Dt,true,false);
        Worker.Animate(Dt,true);
        for (auto& Unit:Units) Unit.Tick(Dt,false,true);
        ShowHUD({},Dt);
        return;
    }
    if (Recovery.Active())
    {
        ShowHUD({},Dt,true);
        Recovery.Tick(*this,Dt);
        if (!Recovery.Active()) ReleaseRecovery();
        return;
    }
    if (Climbing>=0)
    {
        Climb(Dt);
        Worker.Animate(Dt,true);
        ShowHUD({},Dt,true);
        Hide("Aim",true);
        return;
    }
    const bool Concealed=Hideouts.bHidden || Hideouts.Transition>=0;
    if (Movement->IsFalling()) Pressed.Remove(EKeys::C);
    Locomotion(Dt,Concealed || Worker.Rig.Traverse.Active());
    Worker.Update(Dt,Concealed,false);
    Recharge(Dt);
    Worker.Animate(Dt,Concealed);
    const bool Lit=Worker.Value("torch")==TEXT("On") || !Dark || Fuse;
    const bool HiddenFromPatrol=Concealed || UnderRack();
    if (!Clear)
        for (auto& Unit:Units)
            if(Unit.Tick(Dt,Lit,HiddenFromPatrol) && Warn<Time && bLethal)
            {
                Sound("Fault",.51f);
                Hurt(36);
                Warn=Time+1.24;
            }
    if (HasDied()) { ShowHUD({},Dt,true); return; }
    if (ReadingSlip)
    {
        if (Hit(EKeys::E) || Hit(EKeys::LeftMouseButton) || !Near("Farewell",245) || Climbing>=0)
            ReadingSlip=false;
        ShowHUD({},Dt);
        return;
    }
    const bool Flying=Field.Busy() && !Field.bHeld;
    if(Flying) Field.Update(Dt);
    FString Hint;
    if (Hideouts.Transition>=0) Hideouts.Animate(Dt);
    else if (!Worker.Rig.Traverse.Active())
    {
        const int Target=Field.bHeld?-1:Hideouts.TargetLocker();
        if (Target>=0 || Hideouts.bHidden)
        {
            Hint=Hideouts.bHidden?TEXT("E   Leave locker"):TEXT("E   Hide");
            if (Hit(EKeys::E) && !Movement->IsFalling())
            {
                if (!Hideouts.bHidden && Worker.Value("torch")==TEXT("On")) Worker.Action("torch");
                Hideouts.Begin(Target);
            }
        }
        else
        {
            if (Field.bHeld && !Held.Contains(EKeys::RightMouseButton) && (AtLadder(0) || AtLadder(1)))
            {
                Hint=TEXT("E   Climb");
                if (Hit(EKeys::E))
                {
                    Field.PutBack();
                    BeginClimb(AtLadder(0)?0:1);
                }
            }
            else if (!Flying) Hint=Field.Update(Dt);
            if(Hint==TEXT("E"))
            {
                bool Medicine=false;
                for (FName Kit:Field.Kits)
                {
                    const FVector Dir=Part(Kit)->GetActorLocation()-Eye;
                    if (Health<100 && !Part(Kit)->IsHidden() && Dir.Size()<221 && (Dir.GetSafeNormal()|Forward)>.974)
                        Medicine=true;
                }
                Hint=Medicine?TEXT("E   Use first aid"):TEXT("E   Pick up");
            }
            if (Field.bHeld && !Held.Contains(EKeys::RightMouseButton))
            {
                const FString ConsoleHint=UseConsole();
                if (LookingAtScreen)
                {
                    if (Hit(EKeys::LeftMouseButton)) Field.PutBack();
                    Hint=ConsoleHint;
                }
            }
            if (Awake && !Safe && (Field.Busy() || Flying))
            {
                // A thrown item may still be in flight when the runner reaches the button.
                const bool Press=Hit(EKeys::E);
                const FString SwitchHint=DoorAction(Press);
                if (!SwitchHint.IsEmpty()) Hint=SwitchHint;
                if (Press && Sealing && Field.bHeld) Field.PutBack();
            }
            else if (Hint.IsEmpty() && !LookingAtScreen && !Field.Busy()) Hint=Use(Hit(EKeys::E),Dt);
        }
    }
    if (Hint.IsEmpty() && Time<NoticeUntil && !Concealed) Hint=Message;
    if (Hint.IsEmpty() && Time>2.7 && Time<5.7 && !Powered && !RailDown && Worker.Value("torch")!=TEXT("On"))
        Hint=TEXT("L   Flashlight");
    if(Hold<0)
    {
        Charge=0;
        HeldTask=NAME_None;
        if(!Powered) Breaker=FMath::Max(0.,Breaker-Dt*4.);
    }
    Hands.Update(*this,Dt,HeldTask,Charge,Unbraced,Unpin,Pushed,Push,
                 !Concealed && !Worker.Rig.Third && !Worker.Rig.Traverse.Active() && Climbing<0);
    ShowHUD(Hint,Dt,Worker.Rig.Traverse.Active());
}
#if !UE_BUILD_SHIPPING
bool CheckOpeningRoute(FFactoryGame& Game);
// Explicit local mix review. Use -DeterministicAudio at 45 Hz; never run during normal play.
void FFactoryOpening::AudioTest(int Frame)
{
    bLethal=false;
    // NullRHI skips GameViewportClient::Draw, which normally updates the listener.
    if (auto Device=World->GetAudioDevice())
        Device->SetListener(World,0,FTransform(Player->GetControlRotation(),Pawn->GetPawnViewLocation()),0.f);
    auto Visit=[this](FVector Point){
        Place(Point+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+4),0);
    };
    // Start at the opening, after the motors have cleared the capsule.
    if (Frame>=877 && Frame<1085)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector::ForwardVector,1.f);
    }
    switch(Frame)
    {
    case 10:
        Expect(LocalSounds.Num()==11+int(Sounds.Contains("Radio")) && Rain.IsValid() && Air.IsValid() && Rain->Sound==Sounds.FindRef("Rain") && WeatherMix<.01,
               TEXT("Opening kit and exterior rain playing"));
        Expect(!Underscore.IsValid() && Sounds.Contains("ServoStep") && Sounds.Contains("StrikeDrive") &&
               Sounds.Contains("CraneBrake") && Sounds.Contains("HighBay"),TEXT("High bay audio loaded, yard quiet"));
        UAudioMixerBlueprintLibrary::StartRecordingOutput(World,50.f);break;
    case 301:
        JumpTo(1);
        Visit(Pos("Radio")+FVector(-95,0,Pos("Start1").Z-Pos("Radio").Z));
        break;
    case 307: Player->SetControlRotation((Pos("Radio")-Eye).Rotation());break;
    case 315:
        Expect(Powered && RadioMuted && !Radio.IsValid(),TEXT("Restoring power leaves the radio silent"));
        Pressed.Add(EKeys::E);break;
    case 338:
    {
        Expect(WeatherMix>.95,TEXT("Staff room screens the rain"));
        if (Sounds.Contains("Radio")) Expect(Radio.IsValid() && Radio->IsPlaying(),TEXT("Diegetic radio at the timekeeper window"));
        Pressed.Add(EKeys::E);break;
    }
    case 344:
    {
        Expect(RadioMuted && !Radio.IsValid(),TEXT("Switching the radio off stops playback"));
        const auto Window=Pos("BoothWindow");
        Visit(FVector(Window.X+105.,Window.Y,Pos("Start1").Z));
        break;
    }
    case 365:
        Expect(WeatherMix>.95 && Rain.IsValid() && Rain->VolumeMultiplier<.04f,
               TEXT("Rain stays muffled at the booth window"));
        JumpTo(3);break;
    case 570: Expect(!Radio.IsValid(),TEXT("No radio sound under Dispatch"));JumpTo(5);break;
    case 574: Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 580: Pressed.Add(EKeys::LeftMouseButton);break;
    case 622: Expect(Awake && Wake.IsValid() && Wake->IsPlaying(),TEXT("Wake playing at the first worker"));break;
    case 681: Visit(Pos("Route0_2"));break;
    case 1081:
        if (Meter.IsValid())
        {
            double Remaining=Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn));
            UE_LOG(LogTemp,Display,TEXT("Opening sprint test: %.2f seconds left at %s"),Remaining,*Feet().ToString());
            Expect(!bExhausted && Remaining>0 && Remaining<3.0 && Feet().X>Pos("Route0_3").X,
                   TEXT("Still sprinting on the escape route after four seconds"));
        }
        else Expect(false,TEXT("Live stamina meter"));
        break;
    case 645: Expect(Underscore.IsValid() && Underscore->IsPlaying() && ScoreLevel>0 && ScoreLevel<=.0721,
                    TEXT("Subdued score under the storage rows"));break;
    case 1090: JumpTo(7);Visit(Pos("Blackout"));break;
    case 1145: Expect(Dark && Units[1].HasSearchlight(),TEXT("Blackout followed by patrol"));break;
    case 1165: Visit(Units[1].Position()+FVector(220,0,500));break;
    case 1179: Expect(!Units[1].IsChasing(),TEXT("Overhead target stays outside patrol cone"));break;
    case 1185:
        Expect(Crane.Automatic() && Crane.Load()=="Freight0" && Units[1].IsPatrolling(),
               TEXT("Routine pickup leaves the high bay patrol on its route"));break;
    case 1195: Visit(Units[1].Position()+FVector(220,0,0));break;
    case 1211: Expect(Units[1].IsChasing(),TEXT("High bay visual lock"));Visit(Pos("Start7"));break;
    case 1400: Expect(Underscore.IsValid() && Underscore->IsPlaying() && ScoreLevel>.09 && ScoreLevel<.11,
                     TEXT("Score recovers after the blackout"));break;
    case 1415: JumpTo(8);break;
    case 1450: Expect(Crane.Automatic() && Winch.IsValid() && Winch->IsPlaying(),TEXT("Crane drive audible on the maintenance walk"));break;
    case 1555: Expect(Winch.IsValid() && Winch->IsPlaying(),TEXT("Continuous winch in autonomous travel"));break;
    case 1655: Expect(Crane.Cab().X<Pos("Cab0").X-300,TEXT("Live trolley takes its motor sound along the tracks"));break;
    case 1775: JumpTo(8);break;
    case 1790: Visit(Pos("CargoLift")+FVector(400,0,0));break;
    case 1845:
        JumpTo(0);
        Expect(!Underscore.IsValid() && ScoreLevel==0,TEXT("Restart clears the score"));
        Expect(!Winch.IsValid() || !Winch->IsPlaying(),TEXT("Retry stops the winch"));
        UAudioMixerBlueprintLibrary::StopRecordingOutput(World,EAudioRecordingExportType::WavFile,
            TEXT("FactoryOpeningMix"),TEXT(""));break;
    case 1975: FinishTest();break;
    }
}
void FFactoryOpening::WalkTest()
{
    // Validate the actual capsule, including turns, inertia and climbing.
    // Damage is disabled for this route check. Perception and pursuit stay live.
    bLethal=false;
    // Paused input (e.g. a blackout) is not time spent walking into an obstacle.
    if (InBayWalk || (Safe && Near("Start7",105)))
    {
        if (!InBayWalk) { InBayWalk=true; BayAt=TestStep; }
        WalkBay();
        return;
    }
    if (Recovery.Active() || Climbing>=0 || Worker.Rig.Traverse.Active() || TestStep<6) { LastArrival=TestStep; return; }
    const bool Shortcut=FParse::Param(FCommandLine::Get(),TEXT("OpeningEscape"));
    if (Shortcut && Leg==0)
        while(Base.Contains(Indexed(TEXT("Walk"),Leg)) && !Part(Indexed(TEXT("Walk"),Leg))->ActorHasTag("TapApproach")) ++Leg;
    const FName Key=Indexed(TEXT("Walk"),Leg);
    if (!Base.Contains(Key) || TestStep-LastArrival>980)
    {
        Expect(false,*FString::Printf(TEXT("Stopped before %s"),*Key.ToString()));
        FinishTest();
        return;
    }
    const FVector Offset=Pos(Key)-Feet();
    auto* Destination=Part(Key);
    const bool InRange=Offset.Size2D()<17 && FMath::Abs(Offset.Z)<23;
    if (Destination->ActorHasTag("TapRoof") && Movement->IsFalling() &&
        Feet().Z<Pos("BreachLip").Z-38. && !CrossFrame)
    {
        CrossFrame=TestStep;
        UE_LOG(LogTemp,Display,TEXT("Dropping inside the breach at %s with vertical velocity %.1f"),
               *Feet().ToString(),Movement->Velocity.Z);
    }
    if (Destination->ActorHasTag("TapFall") && (Fallen || InRange))
    {
        if (!OnBelt) return;
    }
    else if (!InRange)
    {
        const auto Direction=Offset.GetSafeNormal2D();
        Player->SetControlRotation(Direction.Rotation());
        if (Transfer && !Safe && Feet().X>Pos("TransferL").X-28.) Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(Direction,1.f);
        return;
    }
    auto Try=[&](FName Name,bool Done,bool HoldKey){
        if (Done) return false;
        FVector Target=Pos(Name);
        if(Name=="Obstruction" || Name=="Brace")Target.Z+=96;
        Player->SetControlRotation((Target-Eye).Rotation());
        if (HoldKey) Held.Add(EKeys::E);
        Pressed.Add(EKeys::E);
        return true;
    };
    if (Destination->ActorHasTag("TapConsole") && !Transfer)
    {
        Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());
        if (!Transfer) Pressed.Add(EKeys::LeftMouseButton);
        return;
    }
    if (Destination->ActorHasTag("TapAnnex"))
    {
        if (!AnnexOpen)
        {
            Player->SetControlRotation((Pos("FuseLeaf")-Eye).Rotation());
            Pressed.Add(EKeys::E);
        }
        if (SwingDoor<1.) return;
    }
    if (Destination->ActorHasTag("TapSeal"))
    {
        if (!Safe && !Sealing)
        {
            Player->SetControlRotation((Pos("FireSwitch")-Eye).Rotation());
            Pressed.Add(EKeys::E);
        }
        if (Interlock<1.) return;
    }
    if ((Destination->ActorHasTag("TapGate") && (Try("HoldControl",Revealed,false) || Split<.94)) ||
        (Destination->ActorHasTag("TapBrace") && (Try("Brace",Unbraced,true) || Unpin<1)) ||
        (Destination->ActorHasTag("TapCart") && Try("Obstruction",Pushed,true)) ||
        (Destination->ActorHasTag("TapCheck") && Try("DoorPanel",PanelTried,false)) ||
        (Destination->ActorHasTag("TapFuse") && (Try("FuseCover",Cabinet,false) || Lid<1 || Try("BreakerHandle",Powered,true))) ||
        (Destination->ActorHasTag("TapShutter") && (Try("DoorPanel",Entry,false) || Door<.94)) ||
        (Destination->ActorHasTag("TapCollect") && Try("Stone0",Field.bHeld,false))) return;
    if (Destination->ActorHasTag("TapCast") && !RailDown)
    {
        if (Field.bHeld) AimThrow();
        return;
    }
    if (Destination->ActorHasTag("TapClimb"))
    {
        const int Index=JumpIssued ? 1 : 0;
        Player->SetControlRotation(Base.FindChecked(Indexed(TEXT("Climb"),Index)).Rotator());
        if (!AtLadder(Index)) return;
        Pressed.Add(EKeys::E);
    }
    if (Destination->ActorHasTag("TapRoof") && (Movement->IsFalling() || Checkpoint!=2)) return;
    if (Destination->ActorHasTag("TapRoof"))
        Expect(CrossFrame && Checkpoint==2 && !Fallen && !Recovery.Active() && Health==100,
               TEXT("Short physical drop lands on the bridge without triggering the main impact"));
    if (Shortcut && Destination->ActorHasTag("TapRoof"))
    {
        Expect(!Entry && !Powered && !Cabinet && !Pushed && !PanelTried && RailDown && JumpIssued && !Field.Busy() &&
            !Player->IsMoveInputIgnored(),TEXT("Fire escape from spawn by real throw, no door or power"));
        Action("retry");
        Expect(Checkpoint==2 && !Entry && !Powered && !Pushed && !Cabinet && RailDown && Near("Start2",55),
            TEXT("Retry on the bridge keeps the bypassed gate intact"));
        FinishTest();
        return;
    }
    if (Destination->ActorHasTag("TapUse")) Pressed.Add(EKeys::E);
    if (Destination->ActorHasTag("TapJump"))
    {
        Pawn->AddMovementInput(Offset.GetSafeNormal2D(),1.f);
        Pressed.Add(EKeys::SpaceBar);
        JumpIssued=true;
    }
    UE_LOG(LogTemp,Display,TEXT("Walk reached %d at %s"),Leg,*Feet().ToString());
    LastArrival=TestStep;
    ++Leg;
}
void FFactoryOpening::TestFrame(int Frame)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("IntakeTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CraneRoutes")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CraneTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CraneWalk"))) { CheckCrane(Frame); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("CrawlRuns"))) { CheckCrawl(Frame); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningAccessTest"))) { CheckAccess(Frame); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningAudioTest"))) { AudioTest(Frame); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningThrough")) || FParse::Param(FCommandLine::Get(),TEXT("OpeningEscape"))) { WalkTest(); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningHesitate")) || FParse::Param(FCommandLine::Get(),TEXT("OpeningDash")) || FParse::Param(FCommandLine::Get(),TEXT("OpeningWait")))
    { TransferTest(Frame,FParse::Param(FCommandLine::Get(),TEXT("OpeningWait")));return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningContact")))
    {
        if (Frame==5) JumpTo(5);
        if (Frame==10) Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());
        if (Frame==16) Pressed.Add(EKeys::LeftMouseButton);
        if (Frame==95) Expect(Units[0].IsWaking() && Health==100,TEXT("Warning before first attack"));
        if (Frame==205) Expect(Units[0].IsChasing() && Health==100,TEXT("Four seconds of response time"));
        if (Health<100 || Frame==500)
        {
            UE_LOG(LogTemp,Display,TEXT("Opening contact %.2f seconds after click, remaining health %d"),(Frame-16)/45.,Health);
            Expect(Health==64 && Frame>241 && Frame<500,TEXT("First real contact after five seconds or more"));
            FinishTest();
        }
        return;
    }
    if (Frame>=262 && Frame<270 && Field.bHeld) AimThrow();
    auto Visit=[this](FName Name){
        Place(Pos(Name)+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+3),0);
    };
    auto Stand=[this](FName Key,double X,double Z,double Yaw){
        const FVector P=Pos(Key);
        Place({P.X+X,P.Y,Z+Pawn->GetSimpleCollisionHalfHeight()+3},Yaw);
    };
    if ((Frame>=9 && Frame<=38) || (Frame>=71 && Frame<117) || (Frame>=142 && Frame<152) || (Frame>=174 && Frame<227))
        Held.Add(EKeys::E);
    switch(Frame)
    {
    case 3:
        Expect(SprintCapacity==6.5 && Meter.IsValid() &&
            Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn))==SprintCapacity,
            TEXT("Opening sprint reserve at spawn"));
        Expect(Lamp.Ready() && Worker.Enabled(),TEXT("Worker and volumetric light"));
        Expect(Hideouts.Lockers.Num()>=6 && Field.Throwables.Num()>=3,TEXT("Functional lockers and props"));
        Expect(Grid.Num()>=13,TEXT("Lighting bus and fixture group"));
        Expect(LastBus==0 && !LocalBuses[0].IsEmpty() && !LocalBuses[1].IsEmpty() && !Entry && !Cabinet && Lid==0 && !RailDown && Drop<0 && !Fallen && !Awake && !Units[0].HasSearchlight(),TEXT("Cold start"));
        Stand("DoorPanel",-115,0,0);break;
    case 6: Pressed.Add(EKeys::E);break;
    case 8:
        Expect(!Entry && PanelTried && DisplayState=="NO POWER",TEXT("Door reports no power on attempt"));
        Stand("Brace",-116,0,0); break;
    case 69: Expect(Unbraced && Unpin==1 && !Pushed && !Entry,TEXT("Separate obstruction clears first"));
        Stand("Obstruction",-145,0,0);break;
    case 111: Hands.Reset();AnnexOpen=true;SwingDoor=1.;Stand("FuseCover",-138,0,0);break;
    case 114: Expect(!Cabinet && Breaker==0,TEXT("Holding E cannot operate a covered fuse"));break;
    case 117: Pressed.Add(EKeys::E);break;
    case 122: Expect(Pushed && !Entry && Cabinet && Lid>0 && Lid<1,TEXT("Cart clear and cabinet swinging open"));break;
    case 142: Expect(Lid==1 && Part("FuseCover")->GetActorLocation().Y<Pos("CoverHinge").Y,TEXT("Hinged cover clears the handle"));break;
    case 150: Expect(!Powered && Breaker>0,TEXT("Fuse travels before latching"));break;
    case 172: Expect(!Powered && Breaker==0,TEXT("Released fuse returns to off"));break;
    case 228:
        Expect(Powered && LastBus==1 && Push==1 && !Entry,TEXT("Supply live, shutter still closed"));Stand("DoorPanel",-115,0,0);break;
    case 232: Pressed.Add(EKeys::E);break;
    case 236: Expect(Entry && !RailDown,TEXT("Staff entry independent of ladder"));Visit("CheckCollect");break;
    case 238: Player->SetControlRotation((Pos("Stone0")-Eye).Rotation());break;
    case 242: Pressed.Add(EKeys::E);break;
    case 245: Expect(Field.bHeld && Field.Throwables[Field.Item].Name=="Stone0",TEXT("Pick up yard stone"));Visit("CheckCast");break;
    case 270: Expect(!Field.Flight.IsEmpty() && Drop<0,TEXT("Aimed throw in flight"));break;
    case 301: Expect(Drop>0 && Drop<1 && !RailDown && !AtLadder(0) &&
        Part("RailHit")->GetStaticMeshComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore,
        TEXT("Moving ladder cannot trap a player underneath"));break;
    case 350:
        Expect(RailDown && FMath::Abs(Part("SlideRail")->GetActorLocation().Z-Pos("Climb0").Z-4.)<.1,
               TEXT("Ladder settles at ground level"));
        JumpTo(1,true);
        Expect(Entry && RailDown && Drop==1,TEXT("Staff checkpoint keeps lowered ladder"));
        Visit("Climb0");break;
    case 381: Pressed.Add(EKeys::E);break;
    case 530: Expect(Near("Top0",50),TEXT("Facade ladder landing"));Visit("Climb1");break;
    case 535: Pressed.Add(EKeys::E);break;
    case 684: Expect(Near("Top1",50),TEXT("Upper ladder landing"));Visit("Start2");break;
    case 686: Expect(BridgeCount==1,TEXT("Only the first bridge light comes on"));Stand("Relay1",0,Pos("Start2").Z,0);break;
    case 687: Visit("Snap"); break;
    case 762:
        Expect(BridgeCount==3 && Fallen && OnBelt && Health==18 && Recovery.Active() && Player->IsMoveInputIgnored(),
               TEXT("Impact, loss of consciousness and severe injury"));break;
    case 823: Pressed.Add(EKeys::E);break;
    case 831: Expect(!Open && Recovery.Active() && !CanOpenMenu(),TEXT("No actions while unconscious"));break;
    case 924: Expect(Recovery.Active() && Health==18,TEXT("Slow recovery retains injury"));break;
    case 1095:
        Expect(Recovery.Active(),TEXT("Extra second of darkness keeps recovery active"));break;
    case 1137:
        Expect(!Recovery.Active() && !Player->IsMoveInputIgnored() && !Player->IsLookInputIgnored() && Health==18,
            TEXT("Regain full control after impact"));
        JumpTo(3);
        Expect(Health==18 && OnBelt && !Recovery.Active(),TEXT("Resume injured without replaying impact"));
        for (FName Kit:Field.Kits)
            if (FVector::Dist2D(Pos(Kit),Pos("Landing"))<1250)
            {
                Stand(Kit,-125,Pos("Start4").Z,0);
                Player->SetControlRotation(FRotator(-27,0,0));
                break;
            }
        break;
    case 1142: Pressed.Add(EKeys::E);break;
    case 1144:
        Expect(Health==100 && Field.Kits.ContainsByPredicate([this](FName Name){return Part(Name)->IsHidden();}),
               TEXT("First aid after the fall restores full health"));
        Stand("BypassSwitch",-110,Pos("OfficeTop").Z,0);break;
    case 1145: Pressed.Add(EKeys::E);break;
    case 1146: Expect(Open,TEXT("Bypass released")); JumpTo(4);Visit("ControlStand");break;
    case 1149: Player->SetControlRotation((Pos("HoldControl")+FVector(0,0,42)-Eye).Rotation());break;
    case 1152: Pressed.Add(EKeys::E);break;
    case 1164: Expect(Revealed && Split==0 && !Awake,TEXT("Seal vents before reveal"));break;
    case 1202:
        Expect(Split>0 && Split<1 && Part("SealL")->GetActorLocation().Y<Pos("SealL").Y &&
            Part("SealR")->GetActorLocation().Y>Pos("SealR").Y,TEXT("Storage doors part in opposite directions"));
        break;
    case 1327:
        Expect(Split==1 && !Transfer && !Awake,TEXT("Dormant storage fully visible"));
        JumpTo(3);
        break;
    case 1328: Place(Pos("ShiftScreen0")+FVector(0,110,StandingHalfHeight+4-145),-90);break;
    case 1332: Player->SetControlRotation((Pos("ShiftScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1336: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1339:
        Expect((Viewed&1) && !Open,TEXT("Clickable shift roster independent of bypass"));
        JumpTo(5);break;
    case 1342: Player->SetControlRotation((Pos("TransferScreen0")-Eye).Rotation());break;
    case 1346: Pressed.Add(EKeys::LeftMouseButton);Pressed.Add(EKeys::E);break;
    case 1349:
        Expect(!Transfer && !Awake,TEXT("Neither E nor click outside button can trigger alarm"));
        Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1353: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1356: Expect(Transfer && !Awake && ExitTravel>0,TEXT("Terminal starts the transfer gate before alarm"));break;
    case 1400:
        Expect(Awake && Units[0].IsWaking() && Units[0].HasSearchlight() &&
            FVector::Dist2D(Feet(),Units[0].Position())>1400,TEXT("Wake light across the aisle, time to turn"));
        JumpTo(5,true);
        Expect(!Transfer && ExitTravel==0 && !Awake && !Units[0].HasSearchlight() && Split==1,
               TEXT("Retry during alert restores transfer desk and sleeping unit"));break;
    case 1404: Player->SetControlRotation((Pos("TransferScreen0")-FVector(0,0,14)-Eye).Rotation());break;
    case 1409: Pressed.Add(EKeys::LeftMouseButton);break;
    case 1519: Expect(Units[0].IsWaking() && FVector::Dist2D(Units[0].Position(),Pos("Guard0"))<1,
        TEXT("Robot stays put through the warning"));break;
    case 1570: Expect(Units[0].IsChasing() && FVector::Dist2D(Units[0].Position(),Pos("Guard0"))>55,
        TEXT("First unit advances after warning"));Visit("Refuge");break;
    case 1572:
        Expect(!Safe && !Sealing && Seal==0 && Checkpoint==5,TEXT("Inside the lobby the pursuit is still live"));
        JumpTo(6);
        Visit("Blackout");break;
    case 1614: Expect(Dark && !Fuse && Units[1].HasSearchlight(),TEXT("High bay blackout and searchlights"));Visit("Fuse");break;
    case 1615: Pressed.Add(EKeys::E);break;
    case 1617: Expect(Fuse,TEXT("Optional circuit reset"));JumpTo(8);break;
    case 1620: Pressed.Add(EKeys::E);break;
    case 1621: Expect(Crane.Automatic() && !Driving,TEXT("Catwalk cannot remotely operate the crane"));break;
    case 1841:
        Expect(Crane.Cab().X<Pos("Cab0").X-300,TEXT("Autonomous trolley works without a passenger"));
        BenchLift();
        Expect(Crane.Clear() && Part("CargoLift")->GetActorLocation().Z>Pos("CargoLift").Z+550,TEXT("Gate S4 clear"));
        Expect(!Base.Contains("Guard2") && !Base.Contains("Route2_0") && UE_ARRAY_COUNT(Units)==3,TEXT("Only two live high bay patrols"));
        for(int I=1;I<UE_ARRAY_COUNT(Units);++I)
            Expect(FVector::Dist2D(Units[I].Position(),Pos(Indexed(TEXT("Guard"),GuardIds[I])))>35,TEXT("Patrol moving"));
        Visit("Clear");break;
    case 1844:
        Expect(Clear,TEXT("Staff return"));
        Seal=0;Fixtures();CheckOpeningRoute(*this);
        JumpTo(0);break;
    case 1847:
        Expect(!Fallen && !Dark && !Awake && Crane.Automatic() && !Crane.Clear() && !Clear && Health==100,TEXT("Clean restart"));
        Expect(!Unbraced && !Revealed && !Transfer && LastBus==0 && !Powered && !Pushed && !PanelTried && Breaker==0 && !Cabinet && Lid==0 && !RailDown && Drop<0 &&
               !Part("Stone0")->IsHidden(),TEXT("Reset supply, cabinet, ladder and stone"));
        if(Meter.IsValid()) Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn),0.);
        if(Recovering.IsValid()) Recovering->SetPropertyValue_InContainer(Pawn,true);
        Worker.Action("torch");break;
    case 1851: Player->SetControlRotation({0,75,0});break;
    case 1854: Expect(Lamp.LagDegrees()>.05 && Lamp.LagDegrees()<=11.01,TEXT("Bounded flashlight response"));break;
    case 1889:
        Expect(Lamp.LagDegrees()<.1,TEXT("Beam settles on centre"));
        break;
    case 1989:
        Expect(LastReserve>=6.49 && !bExhausted,TEXT("Recover full sprint in under 3.2 seconds"));
        Hurt(100);break;
    case 2030: Pressed.Add(EKeys::R);break;
    case 2036:
        Expect(!HasDied() && Health==100 && Near("Start0"),TEXT("Death and retry"));
        Expect(Meter.IsValid() && Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn))==6.5
               && !bExhausted,TEXT("Full sprint reserve after retry"));
        Visit("CheckCollect");break;
    case 2039: Player->SetControlRotation((Pos("Stone0")-Eye).Rotation());break;
    case 2043: Pressed.Add(EKeys::E);break;
    case 2046: Player->SetControlRotation({-20,180,0});break;
    case 2051: Held.Add(EKeys::RightMouseButton); Pressed.Add(EKeys::LeftMouseButton);break;
    case 2054: Expect(!Field.Flight.IsEmpty(),TEXT("Miss leaves hand"));break;
    case 2150:
        Expect(!RailDown && Drop<0 && !Field.Busy() && !Part("Stone0")->IsHidden() &&
               Part("Stone0")->GetActorLocation().Equals(Pos("Stone0"),.1),TEXT("Miss returns stone and keeps ladder raised"));
        Visit("Climb0");break;
    case 2155: Pressed.Add(EKeys::E);break;
    case 2160:
        Expect(Climbing<0 && !RailDown,TEXT("E alone cannot lower the fire escape"));
        JumpTo(2);
        Stand("BreakSpill",-115,Pos("Start1").Z,0);break;
    case 2165: Player->SetControlRotation((Pos("BreakSpill")-Eye).Rotation());break;
    case 2170: Pressed.Add(EKeys::E);break;
    case 2173:
        Expect(Field.bHeld && Field.Throwables[Field.Item].Name=="BreakSpill",TEXT("Overturned cup is reachable"));
        Visit("Climb0");break;
    case 2178: Pressed.Add(EKeys::E);break;
    case 2182:
        Expect(!Field.Busy() && Climbing==0 && Part("BreakSpill")->GetActorLocation().Equals(Pos("BreakSpill"),.1),
               TEXT("Climb even with hands full"));
        JumpTo(0);
        Expect(!Player->IsMoveInputIgnored() && !RailDown,TEXT("Reset during climb"));
        JumpTo(3);Place(Pos("ShiftScreen1")+FVector(0,110,StandingHalfHeight+4-145),-90);break;
    case 2187: Player->SetControlRotation((Pos("ShiftScreen1")-FVector(0,0,14)-Eye).Rotation()); break;
    case 2192: Pressed.Add(EKeys::LeftMouseButton);break;
    case 2195:
        Expect((Viewed&2) && !Open,TEXT("Missed call page on the second CRT"));
        Place(Pos("ShiftScreen2")+FVector(0,110,StandingHalfHeight+4-145),-90);break;
    case 2199: Player->SetControlRotation((Pos("ShiftScreen2")-FVector(0,0,14)-Eye).Rotation());break;
    case 2204: Pressed.Add(EKeys::LeftMouseButton);break;
    case 2207:
        Expect(Open && Shutter>0,TEXT("Third CRT opens the bypass without touching the wall switch"));
        JumpTo(5);Place(Pos("TransferScreen1")+FVector(-110,0,StandingHalfHeight+4-145),0);break;
    case 2212:
        Field.PickUp(0);
        Player->SetControlRotation((Pos("TransferScreen1")-FVector(0,0,14)-Eye).Rotation());break;
    case 2217: Pressed.Add(EKeys::LeftMouseButton);break;
    case 2221:
        Expect((Viewed&16) && !Field.Busy() && !Transfer && !Awake,TEXT("Held item stowed, manifest safe to inspect"));
        JumpTo(1);Stand("Farewell",-108,Pos("Start1").Z,0);break;
    case 2225: Player->SetControlRotation((Pos("Farewell")-Eye).Rotation());break;
    case 2229: Pressed.Add(EKeys::E);break;
    case 2232: Expect(ReadingSlip,TEXT("Evacuation note readable at the clock window"));Pressed.Add(EKeys::E);break;
    case 2236:
        Expect(!ReadingSlip,TEXT("Put down note"));Stand("Radio",-95,Pos("Start1").Z,0);break;
    case 2239: Player->SetControlRotation((Pos("Radio")-Eye).Rotation());break;
    case 2242: Pressed.Add(EKeys::E);break;
    case 2246:
        Expect(RadioMuted!=Sounds.Contains("Radio"),TEXT("Radio switch respects optional recording"));
        JumpTo(6);
        Stand("FireDoor",Pawn->GetSimpleCollisionRadius()+15,Pos("Start6").Z,180);
        break;
    case 2250:
        Expect(Seal==1 && Part("FireDoor")->GetActorLocation().Equals(Pos("FireDoor"),.1),
               TEXT("Closed fire door stays shut from inside dispatch control"));
        JumpTo(0);
        Expect(RadioMuted && !ReadingSlip && !Powered,TEXT("Cold restart resets the booth"));
        FinishTest();break;
    }
}
void FFactoryOpening::Review()
{
    const int Frame=++ShotFrame;
    if(Frame<=70) return;
    const int I=(Frame-71)/52;
    const int Phase=(Frame-71)%52;
    if(I>14)
    {
        UE_LOG(LogTemp,Display,TEXT("Opening review finished"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        return;
    }
    if(Phase==0)
    {
        JumpTo(I<9 ? I : I==9 ? 4 : I==10 ? 7 : I==12 ? 5 : I==13 ? 3 : 8);
        if (I==0) Player->SetControlRotation({10,4,0});
        if (I==9) Worker.Action("torch");
        if (I==10) { GridPower(false); Worker.Action("torch"); }
        auto Look=[this](FVector Point,FRotator Angle) {
            Place(Point+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+4),Angle.Yaw);
            Player->SetControlRotation(Angle);
        };
        if (I==11) Look(Pos("Route3_1")+FVector(1100,0,0),{0,0,0});
        if (I==12) { Look(Pos("Start5"),{0,188,0}); ReleaseUnit(); }
        if (I==13) Look(Pos("Phone")+FVector(45,180,-100),{-13,-81,0});
        if (I==14) { Look(Pos("Route1_0")+FVector(990,0,0),{0,180,0}); Worker.Action("torch"); }
    }
    if(Phase==45)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Opening-%02d"),I),false,false);
}
#endif
