#include "FactoryOpening.h"
#include "NightDust.h"
#include "Components/TextRenderComponent.h"
#include "Components/AudioComponent.h"
#include "Components/LightComponent.h"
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
    if (!Require({"Obstruction","DoorPanel","BreakerHandle","EntrancePower","Personnel","BoothWindow","Latch","SlideRail","RailHit","Stone0",
                  "Brake","Shoe0","Shoe1","BreakSpill",
                  "FuseCover","CoverHinge","CoverGrip","CoverPlate","Bolt0","Bolt1","Bolt2","Snap","Brittle","DropZone","Leaf",
                  "Phone","BypassSwitch","Bypass","Carrier","CarrierFrame","Release","FireDoor","Refuge",
                  "Blackout","Fuse","Hoist","CargoLift","Clear","Outside","Landing"}) ||
        !RequireSeries(TEXT("Drops"),4) || !RequireSeries(TEXT("Spatter"),5) ||
        !RequireSeries(TEXT("Top"),2) || !RequireSeries(TEXT("Climb"),2) ||
        !RequireSeries(TEXT("Start"),9) || !RequireSeries(TEXT("Guard"),4)) return false;

    for (const auto& Pair:Bindings()) Base.Add(Pair.Key,Pair.Value->GetActorTransform());
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag("Grid") || It->ActorHasTag("GridTube")) Grid.Add(*It);
    for (int I=0;I<4;++I)
    {
        TArray<FVector> Path;
        for (int J=0;;++J)
        {
            FName Id(*FString::Printf(TEXT("Route%d_%d"),I,J));
            if (!Base.Contains(Id)) break;
            Path.Add(Pos(Id));
        }
        if (Path.Num()<2 || !Units[I].Setup(*this,Part(Indexed(TEXT("Guard"),I)),Path,I==0)) return false;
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
        {TEXT("Opening"),EKeys::F6,TEXT("Release carrier"),"Start5"},
        {TEXT("Opening"),EKeys::F7,TEXT("Dispatch control"),"Start6"},
        {TEXT("Opening"),EKeys::F8,TEXT("High bay gallery"),"Start7"},
        {TEXT("Opening"),EKeys::F9,TEXT("Crane station"),"Start8"},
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
        Cabinet=Entry=Pushed=Powered=PanelTried=N>=1;
        RailDown=N>=2;
    }
    else if (Drop>=0) RailDown=true;
    Lid=Cabinet?1.:0.;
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
    Fuse=Hoisting=Clear=false;
    ReadPhone=N>=4;
    Door=Entry?1:0;
    Collapse=Fallen?1:0;
    Cart=Seal=Safe?1:0;
    Shutter=Open?1:0;
    Lift=0;
    Field.Reset(true);
    RestoreVitals();
    Worker.RefillSprint();
    if (N==3) Health=18;
    Lamp.Reset();
    for (auto& Unit:Units) Unit.Reset();
    if (Dark) for(int I=1;I<4;++I) Units[I].Activate();
    GridPower(!Dark);
    Fixtures();
    const auto& Start=Base.FindChecked(Indexed(TEXT("Start"),N));
    Place(Start.GetLocation()+FVector(0,0,StandingHalfHeight+4),Start.Rotator().Yaw);
    Player->SetControlRotation(Start.Rotator());
    Pressed.Reset();
    bOpen=false;
    UE_LOG(LogTemp,Display,TEXT("Opening checkpoint %d"),N);
}
void FFactoryOpening::Action(FName Command)
{
    if (Worker.Action(Command)) return;
    if (Command=="retry") JumpTo(Checkpoint,true);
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
    Travel("Obstruction",FVector(0,280*Smooth(Push),0));
    Travel("BreakerHandle",FVector(0,0,36*Smooth(Breaker)));
    MoveHardware();
    const FName Status=Entry?"OPEN":Powered?"READY":PanelTried?"NO POWER":"ACCESS";
    if (Status!=DisplayState && PanelLabel.IsValid())
    {
        DisplayState=Status;
        PanelLabel->SetText(FText::FromString(Status.ToString().ToUpper()));
        PanelLabel->SetTextRenderColor(Powered?FColor(112,252,174):PanelTried?FColor(255,87,46):FColor(198,180,136));
    }
    Travel("Personnel",FVector(0,0,350*Smooth(Door)));
    Travel("Bypass",FVector(0,0,395*Smooth(Shutter)));
    Travel("Carrier",FVector(0,-346*Smooth(Cart),0));
    Travel("CarrierFrame",FVector(0,0,372*Smooth(Cart)));
    Travel("FireDoor",FVector(0,0,370*(1-Smooth(Seal))));
    Travel("CargoLift",FVector(0,0,600*Smooth(Lift)));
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
    const double Inside=Smooth(P.X,Pos("Outside").X,Pos("Personnel").X+100.);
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
    if (Hum.IsValid()) Hum->SetVolumeMultiplier(Dip*(.08+.09*WeatherMix-(Dark&&!Fuse?.08:0)));
    if (Air.IsValid())
        Air->SetVolumeMultiplier(FMath::Max(.001,.23*Smooth(P.X,Pos("Snap").X-550,Pos("Snap").X)*
                                 (1-Smooth(P.X,Pos("Bypass").X,Pos("Start4").X))));
    // Keep the outside world alive through the booth window. The actual rain
    // volume ends at the edge of the porch, short of the personnel door.
    const bool Outside=P.X<Pos("Snap").X-1100;
    for(int I=0;I<4;++I)
    {
        const FName Key=Indexed(TEXT("Drops"),I);
        Hide(Key,!Outside);
        if (!Outside) continue;
        const double Fall=Wrap(Time*(690+I*73)+I*89,657.9);
        Move(Key,Pos(Key)+FVector(0,0,-Fall));
    }
    for(int I=0;I<5;++I) Hide(Indexed(TEXT("Spatter"),I),!Outside || int(Time*15)%5!=I);
    if (OnBelt && !Recovery.Active() && !Clear && Time>NextNoise)
    {
        NextNoise=Time+FMath::FRandRange(10.f,19.f);
        if (!ReadPhone) Atmosphere("Phone","Call",.41f,.84f);
        else Atmosphere(Dark?"Hoist":Awake?"Refuge":"Release","Pipe",.37f,.71f);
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
        if (Climbing==1) Checkpoint=2;
        Climbing=-1;
    }
}
FString FFactoryOpening::Use(bool Press,double Dt)
{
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
    if (!Awake && Near("Release",265))
    {
        if(Press)
        {
            Awake=true;
            Checkpoint=5;
            Sound("Release");
            Sound("Wheels");
            if(Sounds.Contains("Wake"))
            {
                USoundAttenuation* Range=NewObject<USoundAttenuation>(World);
                Range->Attenuation.bSpatialize=true;
                Range->Attenuation.AttenuationShapeExtents=FVector(900,0,0);
                Range->Attenuation.FalloffDistance=1900.f;
                Wake=UGameplayStatics::SpawnSoundAtLocation(World,Sounds["Wake"],Units[0].Position()+FVector(0,0,130),
                    FRotator::ZeroRotator,.86f,1.f,0.f,Range);
            }
            Units[0].Activate(true);
            Notice(TEXT("Run to Dispatch Control"),2.8);
        }
        return TEXT("E   Release carrier");
    }
    if (!Awake && Near("Carrier",330)) return TEXT("Release at the yellow arrow");
    if (Dark && !Fuse && Near("Fuse",235))
    {
        if (Press) { Fuse=true; Sound("Relay"); GridPower(true); Notice(TEXT("Lighting circuit restored")); }
        return TEXT("E   Reset lighting breaker");
    }
    if (!Hoisting && Near("Hoist",225))
    {
        if (Press)
        {
            Hoisting=true;
            Sound("Relay",.4f);
            if(Sounds.Contains("Hoist"))
            {
                USoundAttenuation* Range=NewObject<USoundAttenuation>(World);
                Range->Attenuation.bSpatialize=true;
                Range->Attenuation.AttenuationShapeExtents=FVector(1400,0,0);
                Range->Attenuation.FalloffDistance=5800.f;
                Winch=UGameplayStatics::SpawnSoundAtLocation(World,Sounds["Hoist"],Pos("CargoLift")+FVector(0,0,1120),
                    FRotator::ZeroRotator,.78f,1.f,0.f,Range);
            }
            else Sound("Hydraulics");
            for (auto& Unit:Units) Unit.HearImpact(Pos("CargoLift"));
        }
        return TEXT("E   Hoist cargo at S4");
    }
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
    if (Pushed) Inc(Push,1.08);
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
    if (Awake) Inc(Cart,1.08);
    if (Safe)
    {
        // An immediate retreat must not strand the player on the wrong side of the door.
        if (P.X<Pos("FireDoor").X+Pawn->GetSimpleCollisionRadius()+20) Seal=0;
        else Inc(Seal,1.15);
    }
    if (Hoisting && Lift<1)
    {
        Inc(Lift,4.6);
        if(Lift>=1)
        {
            if(!Sounds.Contains("Hoist")) Sound("Chain",.48f);
            Notice(TEXT("S4 passage clear"));
        }
    }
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
    if (Open && !Awake && Near("Start4",340)) Checkpoint=4;
    if (Awake && !Safe && (Near("Refuge",152) || P.X>=Pos("Refuge").X))
    {
        Safe=true;
        Checkpoint=6;
        Units[0].Stop();
        Sound("Slide",.55f);
    }
    if (Safe && !Dark && Near("Start7",425)) Checkpoint=7;
    if (Safe && !Dark && P.X>Pos("Start7").X-430 && P.Z<Pos("Blackout").Z+145)
    {
        Dark=true;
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
        for(int I=1;I<4;++I) Units[I].Activate();
        Atmosphere("Blackout","Rattle",.45f,.68f);
    }
    if (!Clear && Lift>.8 && Near("Clear",260))
    {
        Clear=true;
        for(auto& Unit:Units) Unit.Stop();
        Notice(TEXT("S4    ·    End of first section"),7.);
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
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningIntroShots"))) IntroReview();
#endif
    Hold=-1;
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
    if (bOpen) { ShowHUD({},Dt,true); return; }
    if (Worker.Rig.Third)
    {
        Eye=Camera->GetComponentLocation();
        View=Player->GetControlRotation();
        Forward=View.Vector();
    }
    Advance(Dt);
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
    if (!Clear)
        for (auto& Unit:Units)
            if(Unit.Tick(Dt,Lit,Concealed) && Warn<Time && bLethal)
            {
                Sound("Fault",.51f);
                Hurt(36);
                Warn=Time+1.24;
            }
    if (HasDied()) { ShowHUD({},Dt,true); return; }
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
            if (Hint.IsEmpty() && !Field.Busy()) Hint=Use(Hit(EKeys::E),Dt);
        }
    }
    if (Hint.IsEmpty() && Time<NoticeUntil && !Concealed) Hint=Message;
    if(Hold<0)
    {
        Charge=0;
        HeldTask=NAME_None;
        if(!Powered) Breaker=FMath::Max(0.,Breaker-Dt*4.);
    }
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
    if (Frame>=682 && Frame<890)
    {
        Held.Add(EKeys::LeftShift);
        Pawn->AddMovementInput(FVector::ForwardVector,1.f);
    }
    switch(Frame)
    {
    case 10:
        Expect(LocalSounds.Num()==7 && Rain.IsValid() && Air.IsValid() && Rain->Sound==Sounds.FindRef("Rain") && WeatherMix<.01,
               TEXT("Opening kit and exterior rain playing"));
        UAudioMixerBlueprintLibrary::StartRecordingOutput(World,40.f);break;
    case 301: JumpTo(1);break;
    case 338:
    {
        Expect(WeatherMix>.95,TEXT("Staff room screens the rain"));
        const auto Window=Pos("BoothWindow");
        Visit(FVector(Window.X+105.,Window.Y,Pos("Start1").Z));
        break;
    }
    case 365:
        Expect(WeatherMix>.95 && Rain.IsValid() && Rain->VolumeMultiplier<.04f,
               TEXT("Rain stays muffled at the booth window"));
        JumpTo(3);break;
    case 570: JumpTo(5);Visit(Pos("Release")+FVector(-155,0,-64));break;
    case 580: Pressed.Add(EKeys::E);break;
    case 590: Expect(Awake && Wake.IsValid() && Wake->IsPlaying(),TEXT("Wake playing at the first worker"));break;
    case 681: Visit(Pos("Route0_2"));break;
    case 886:
        if (Meter.IsValid())
        {
            double Remaining=Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn));
            UE_LOG(LogTemp,Display,TEXT("Opening sprint test: %.2f seconds left at %s"),Remaining,*Feet().ToString());
            Expect(!bExhausted && Remaining>0 && Remaining<3.0 && Feet().X>Pos("Route0_3").X,
                   TEXT("Still sprinting on the escape route after four seconds"));
        }
        else Expect(false,TEXT("Live stamina meter"));
        break;
    case 895: JumpTo(7);Visit(Pos("Blackout"));break;
    case 950: Expect(Dark && Units[1].HasSearchlight(),TEXT("Blackout followed by patrol"));break;
    case 1000: Visit(Units[1].Position()+FVector(220,0,0));break;
    case 1016: Expect(Units[1].IsChasing(),TEXT("High bay visual lock"));Visit(Pos("Start7"));break;
    case 1220: JumpTo(8);break;
    case 1240: Pressed.Add(EKeys::E);break;
    case 1255: Expect(Hoisting && Winch.IsValid() && Winch->IsPlaying(),TEXT("Winch starts from crane station"));break;
    // Offline audio can advance at a different rate than the fixed-step simulation.
    // Verify the exact motor and brake timing in the capture on the audio clock.
    case 1360: Expect(Winch.IsValid() && Winch->IsPlaying(),TEXT("Continuous winch at the desk"));break;
    case 1460: Expect(Lift==1,TEXT("Hoist clears S4 during mix test"));break;
    case 1580: JumpTo(8);break;
    case 1590: Pressed.Add(EKeys::E);break;
    case 1595: Visit(Pos("CargoLift")+FVector(400,0,0));break;
    case 1650:
        JumpTo(0);
        Expect(!Winch.IsValid() || !Winch->IsPlaying(),TEXT("Retry stops the winch"));
        UAudioMixerBlueprintLibrary::StopRecordingOutput(World,EAudioRecordingExportType::WavFile,
            TEXT("FactoryOpeningMix"),TEXT(""));break;
    case 1780: FinishTest();break;
    }
}
void FFactoryOpening::WalkTest()
{
    // Validate the actual capsule, including turns, inertia and climbing.
    // Damage is disabled for this route check. Perception and pursuit stay live.
    bLethal=false;
    if (Recovery.Active() || Climbing>=0 || Worker.Rig.Traverse.Active() || TestStep<6) return;
    const bool Shortcut=FParse::Param(FCommandLine::Get(),TEXT("OpeningEscape"));
    if (Shortcut && Leg==0) Leg=11;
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
    if (Destination->ActorHasTag("TapFall") && (Fallen || InRange))
    {
        if (!OnBelt) return;
    }
    else if (!InRange)
    {
        const auto Direction=Offset.GetSafeNormal2D();
        Player->SetControlRotation(Direction.Rotation());
        Pawn->AddMovementInput(Direction,1.f);
        return;
    }
    auto Try=[&](FName Name,bool Done,bool HoldKey){
        if (Done) return false;
        FVector Target=Pos(Name);
        if(Name=="Obstruction")Target.Z+=110;
        Player->SetControlRotation((Target-Eye).Rotation());
        if (HoldKey) Held.Add(EKeys::E);
        Pressed.Add(EKeys::E);
        return true;
    };
    if ((Destination->ActorHasTag("TapCart") && Try("Obstruction",Pushed,true)) ||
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
        const int Index=Leg==14 ? 0 : 1;
        Player->SetControlRotation(Base.FindChecked(Indexed(TEXT("Climb"),Index)).Rotator());
        if (!AtLadder(Index)) return;
        Pressed.Add(EKeys::E);
    }
    if (Shortcut && Leg==17)
    {
        Expect(!Entry && !Powered && !Cabinet && !Pushed && !PanelTried && RailDown && JumpIssued && !Field.Busy() &&
            !Player->IsMoveInputIgnored(),TEXT("Fire escape from spawn by real throw, no door or power"));
        Action("retry");
        Expect(Checkpoint==2 && !Entry && !Powered && !Pushed && !Cabinet && RailDown && Near("Start2",55),
            TEXT("Retry on the bridge keeps the bypassed gate intact"));
        FinishTest();
        return;
    }
    if (Destination->ActorHasTag("TapEnd"))
    {
        Expect(Clear && Pushed && PanelTried && Powered && Entry && RailDown && JumpIssued && Fallen && Open && ReadPhone && Awake && Safe &&
               Dark && Lift==1,TEXT("Continuous yard to S4 with no waypoint teleports"));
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
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningAudioTest"))) { AudioTest(Frame); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("OpeningThrough")) || FParse::Param(FCommandLine::Get(),TEXT("OpeningEscape"))) { WalkTest(); return; }
    if (Frame>=200 && Frame<208 && Field.bHeld) AimThrow();
    auto Visit=[this](FName Name){
        Place(Pos(Name)+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+3),0);
    };
    auto Stand=[this](FName Key,double X,double Z,double Yaw){
        const FVector P=Pos(Key);
        Place({P.X+X,P.Y,Z+Pawn->GetSimpleCollisionHalfHeight()+3},Yaw);
    };
    if ((Frame>=9 && Frame<55) || (Frame>=80 && Frame<90) || (Frame>=112 && Frame<165))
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
        Expect(!Entry && !Cabinet && Lid==0 && !RailDown && Drop<0 && !Fallen && !Awake && !Units[0].HasSearchlight(),TEXT("Cold start"));
        Stand("DoorPanel",-115,0,0);break;
    case 6: Pressed.Add(EKeys::E);break;
    case 8:
        Expect(!Entry && PanelTried && DisplayState=="NO POWER",TEXT("Door reports no power on attempt"));
        Stand("Obstruction",-145,0,0); break;
    case 49: Stand("FuseCover",-138,0,0);break;
    case 52: Expect(!Cabinet && Breaker==0,TEXT("Holding E cannot operate a covered fuse"));break;
    case 55: Pressed.Add(EKeys::E);break;
    case 60: Expect(Pushed && !Entry && Cabinet && Lid>0 && Lid<1,TEXT("Cart clear and cabinet swinging open"));break;
    case 80: Expect(Lid==1 && Part("FuseCover")->GetActorLocation().Y<Pos("CoverHinge").Y,TEXT("Hinged cover clears the handle"));break;
    case 88: Expect(!Powered && Breaker>0,TEXT("Fuse travels before latching"));break;
    case 110: Expect(!Powered && Breaker==0,TEXT("Released fuse returns to off"));break;
    case 166:
        Expect(Powered && Push==1 && !Entry,TEXT("Supply live, shutter still closed"));Stand("DoorPanel",-115,0,0);break;
    case 170: Pressed.Add(EKeys::E);break;
    case 174: Expect(Entry && !RailDown,TEXT("Staff entry independent of ladder"));Visit("Walk12");break;
    case 176: Player->SetControlRotation((Pos("Stone0")-Eye).Rotation());break;
    case 180: Pressed.Add(EKeys::E);break;
    case 183: Expect(Field.bHeld && Field.Throwables[Field.Item].Name=="Stone0",TEXT("Pick up yard stone"));Visit("Walk13");break;
    case 208: Expect(!Field.Flight.IsEmpty() && Drop<0,TEXT("Aimed throw in flight"));break;
    case 239: Expect(Drop>0 && Drop<1 && !RailDown && !AtLadder(0) &&
        Part("RailHit")->GetStaticMeshComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore,
        TEXT("Moving ladder cannot trap a player underneath"));break;
    case 288:
        Expect(RailDown && FMath::Abs(Part("SlideRail")->GetActorLocation().Z-Pos("Climb0").Z-4.)<.1,
               TEXT("Ladder settles at ground level"));
        JumpTo(1,true);
        Expect(Entry && RailDown && Drop==1,TEXT("Staff checkpoint keeps lowered ladder"));
        Visit("Climb0");break;
    case 319: Pressed.Add(EKeys::E);break;
    case 468: Expect(Near("Top0",50),TEXT("Facade ladder landing"));Visit("Climb1");break;
    case 473: Pressed.Add(EKeys::E);break;
    case 622: Expect(Near("Top1",50),TEXT("Upper ladder landing"));Visit("Snap");break;
    case 700:
        Expect(Fallen && OnBelt && Health==18 && Recovery.Active() && Player->IsMoveInputIgnored(),
               TEXT("Impact, loss of consciousness and severe injury"));break;
    case 761: Pressed.Add(EKeys::E);break;
    case 769: Expect(!Open && Recovery.Active() && !CanOpenMenu(),TEXT("No actions while unconscious"));break;
    case 947:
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
    case 952: Pressed.Add(EKeys::E);break;
    case 954:
        Expect(Health==100 && Field.Kits.ContainsByPredicate([this](FName Name){return Part(Name)->IsHidden();}),
               TEXT("First aid after the fall restores full health"));
        Visit("BypassSwitch");break;
    case 955: Pressed.Add(EKeys::E);break;
    case 956: Expect(Open,TEXT("Bypass released")); JumpTo(5);Visit("Release");break;
    case 958: Pressed.Add(EKeys::E);break;
    case 960: Expect(Awake && Units[0].IsChasing() && Units[0].HasSearchlight(),TEXT("First unit tracking and lit"));break;
    case 1016: Expect(FVector::Dist2D(Units[0].Position(),Pos("Guard0"))>55,TEXT("First unit moves"));
        Visit("Refuge");break;
    case 1018: Expect(Safe,TEXT("Fire door isolates the pursuit")); Visit("Blackout");break;
    case 1060: Expect(Dark && !Fuse && Units[1].HasSearchlight(),TEXT("High bay blackout and searchlights"));Visit("Fuse");break;
    case 1061: Pressed.Add(EKeys::E);break;
    case 1063: Expect(Fuse,TEXT("Optional circuit reset"));JumpTo(8);break;
    case 1066: Pressed.Add(EKeys::E);break;
    case 1067: Expect(Hoisting,TEXT("Crane engaged"));break;
    case 1287:
        Expect(Lift==1 && Part("CargoLift")->GetActorLocation().Z>Pos("CargoLift").Z+550,TEXT("Gate S4 clear"));
        for(int I=1;I<=3;++I) Expect(FVector::Dist2D(Units[I].Position(),Pos(Indexed(TEXT("Guard"),I)))>35,TEXT("Patrol moving"));
        Visit("Clear");break;
    case 1290:
        Expect(Clear,TEXT("Staff return"));
        Seal=0;Fixtures();CheckOpeningRoute(*this);
        JumpTo(0);break;
    case 1293:
        Expect(!Fallen && !Dark && !Awake && !Hoisting && !Clear && Health==100,TEXT("Clean restart"));
        Expect(!Powered && !Pushed && !PanelTried && Breaker==0 && !Cabinet && Lid==0 && !RailDown && Drop<0 &&
               !Part("Stone0")->IsHidden(),TEXT("Reset supply, cabinet, ladder and stone"));
        if(Meter.IsValid()) Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn),0.);
        if(Recovering.IsValid()) Recovering->SetPropertyValue_InContainer(Pawn,true);
        Worker.Action("torch");break;
    case 1297: Player->SetControlRotation({0,75,0});break;
    case 1300: Expect(Lamp.LagDegrees()>.05 && Lamp.LagDegrees()<=11.01,TEXT("Bounded flashlight response"));break;
    case 1335:
        Expect(Lamp.LagDegrees()<.1,TEXT("Beam settles on centre"));
        break;
    case 1435:
        Expect(LastReserve>=6.49 && !bExhausted,TEXT("Recover full sprint in under 3.2 seconds"));
        Hurt(100);break;
    case 1476: Pressed.Add(EKeys::R);break;
    case 1482:
        Expect(!HasDied() && Health==100 && Near("Start0"),TEXT("Death and retry"));
        Expect(Meter.IsValid() && Meter->GetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn))==6.5
               && !bExhausted,TEXT("Full sprint reserve after retry"));
        Visit("Walk12");break;
    case 1485: Player->SetControlRotation((Pos("Stone0")-Eye).Rotation());break;
    case 1489: Pressed.Add(EKeys::E);break;
    case 1492: Player->SetControlRotation({-20,180,0});break;
    case 1497: Held.Add(EKeys::RightMouseButton); Pressed.Add(EKeys::LeftMouseButton);break;
    case 1500: Expect(!Field.Flight.IsEmpty(),TEXT("Miss leaves hand"));break;
    case 1596:
        Expect(!RailDown && Drop<0 && !Field.Busy() && !Part("Stone0")->IsHidden() &&
               Part("Stone0")->GetActorLocation().Equals(Pos("Stone0"),.1),TEXT("Miss returns stone and keeps ladder raised"));
        Visit("Climb0");break;
    case 1601: Pressed.Add(EKeys::E);break;
    case 1606:
        Expect(Climbing<0 && !RailDown,TEXT("E alone cannot lower the fire escape"));
        JumpTo(2);
        Stand("BreakSpill",-115,Pos("Start1").Z,0);break;
    case 1611: Player->SetControlRotation((Pos("BreakSpill")-Eye).Rotation());break;
    case 1616: Pressed.Add(EKeys::E);break;
    case 1619:
        Expect(Field.bHeld && Field.Throwables[Field.Item].Name=="BreakSpill",TEXT("Overturned cup is reachable"));
        Visit("Climb0");break;
    case 1624: Pressed.Add(EKeys::E);break;
    case 1628:
        Expect(!Field.Busy() && Climbing==0 && Part("BreakSpill")->GetActorLocation().Equals(Pos("BreakSpill"),.1),
               TEXT("Climb even with hands full"));
        JumpTo(0);
        Expect(!Player->IsMoveInputIgnored() && !RailDown,TEXT("Reset during climb"));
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
        if (I==12) { Look(Pos("Release")+FVector(-155,-15,-64),{0,174,0}); Use(true); }
        if (I==13) Look(Pos("Phone")+FVector(45,180,-100),{-13,-81,0});
        if (I==14) { Look(Pos("Route1_0")+FVector(990,0,0),{0,180,0}); Worker.Action("torch"); }
    }
    if(Phase==45)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Opening-%02d"),I),false,false);
}
#endif
