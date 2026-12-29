#include "FactoryStation.h"
#include "FactoryGame.h"
#include "FactoryWorld.h"
#include "ServiceLab.h"
#include "Robot.h"
#include "Components/ArrowComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

AFactoryStation::AFactoryStation()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Floor")));
    Preview=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Footprint"));
    Preview->SetupAttachment(GetRootComponent());
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Preview->SetStaticMesh(Cube.Object);
    Preview->SetHiddenInGame(true);
    Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Preview->SetCanEverAffectNavigation(false);
    Preview->SetCastShadow(false);
    Front=CreateDefaultSubobject<UArrowComponent>(TEXT("OperatorSide"));
    Front->SetupAttachment(GetRootComponent());
    Front->SetRelativeLocationAndRotation({0,0,145},{0,180,0});
    Front->SetHiddenInGame(true);
}

void AFactoryStation::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    const bool Video=Kind==EFactoryStation::Teleoperation || Kind==EFactoryStation::Surveillance;
    const double Height=Video?177.:Kind==EFactoryStation::PowerCabinet?194.:181.;
    Preview->SetRelativeLocation({23.,0,Height*.5});
    Preview->SetRelativeScale3D({Video?.48:.64,Video?.79:1.02,Height*.01});
}

void AFactoryStation::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Host=GetWorld()->GetSubsystem<UFactoryWorld>()) Host->AddStation(this);
}

void AFactoryStation::EndPlay(const EEndPlayReason::Type Reason)
{
    Uninstall();
    Super::EndPlay(Reason);
}

void AFactoryStation::Uninstall()
{
    if (!Module) return;
    Module->Remote.Disconnect(GetWorld()->bIsTearingDown);
    Module->HideHelp();
    Module.Reset();
    Output=Alert=Driving=false;
    if (GetWorld()->bIsTearingDown) return;
    const auto Owned=Children;
    for (auto Child:Owned)
        if (IsValid(Child) && Child->ActorHasTag("WorkshopSystemFixture")) Child->Destroy();
}

void AFactoryStation::Install(FFactoryGame& Game,FRobot* Pilot)
{
    if (Module) return;
    TGuardValue<AActor*> OwnerScope(Game.Stations.Owner,this);
    const FTransform Mount(FRotator(0,GetActorRotation().Yaw,0),GetActorLocation());
    Module=MakeShared<FServiceLab>();
    bRequiresSource=Source!=nullptr;
    Module->Install(Game,static_cast<int>(Kind),Mount);
    if (Kind==EFactoryStation::Surveillance)
    {
        const auto A=CameraOne*Mount, B=CameraTwo*Mount;
        Module->Watch.Setup(Game,A.GetLocation(),A.Rotator());
        Module->DockWatch.Setup(Game,B.GetLocation(),B.Rotator());
    }
    if (Kind==EFactoryStation::Teleoperation)
        Module->Remote.Setup(Game,Mount.TransformPosition(Dock+FVector(0,0,14)),
            Mount.TransformPosition(Relay+FVector(0,0,37)),Pilot);
    Module->Reset();
}

void AFactoryStation::Publish(bool Value,bool Alarm,bool Remote)
{
    const bool ValueChanged=Output!=Value, AlarmChanged=Alert!=Alarm, LinkChanged=Driving!=Remote;
    Output=Value;
    Alert=Alarm;
    Driving=Remote;
    if (ValueChanged) OnOutputChanged.Broadcast(Value);
    if (AlarmChanged) OnAlarmChanged.Broadcast(Alarm);
    if (LinkChanged) OnControlChanged.Broadcast(Remote);
}

void AFactoryStation::ResetStation()
{
    if (Module) Module->Reset();
    Publish(false,false,false);
}

void AFactoryStation::SetEnabled(bool Enabled)
{
    bEnabled=Enabled;
    if (!Enabled)
    {
        if (Module) Module->Remote.Disconnect();
        Publish(false,false,false);
    }
}

void AFactoryStation::SetSource(AFactoryStation* Input)
{
    Source=Input;
    bRequiresSource=Input!=nullptr;
}

bool AFactoryStation::StrikeCamera(AActor* Hit)
{
    return Module && Kind==EFactoryStation::Surveillance &&
        (Module->Watch.Impact(Hit) || Module->DockWatch.Impact(Hit));
}

void AFactoryStation::Step(FFactoryGame& Game,FRobot* Pilot,double Dt,bool Allow,bool Concealed)
{
    if (!Module) return;
    const bool Supplied=bEnabled && (!bRequiresSource || (IsValid(Source) && Source!=this && Source->Output));
    const bool Cabinet=Kind==EFactoryStation::PowerCabinet;
    if (Module->Remote.Active())
    {
        if (!Supplied || Game.HasDied()) Module->Remote.Disconnect();
        else Module->Remote.Drive(Dt,Pilot && Pilot->bVisible);
    }
    {
        TGuardValue<AActor*> OwnerScope(Game.Stations.Owner,this);
        Module->Tick(Dt,Allow && bEnabled && (Supplied || Cabinet || Kind==EFactoryStation::Teleoperation),
            Concealed || !Supplied,Pilot,Supplied);
    }
    bool Value=false;
    switch (Kind)
    {
    case EFactoryStation::Surveillance:
        Value=!Module->Watch.Enabled() && !Module->DockWatch.Enabled();
        break;
    case EFactoryStation::Oscilloscope: Value=Module->Scope.Solved(); break;
    case EFactoryStation::PowerCabinet: Value=Module->Patch.Solved(); break;
    case EFactoryStation::Teleoperation: Value=Module->Remote.Restored(); break;
    }
    Publish(Supplied && Value,Supplied && (Module->Watch.Alarm() || Module->DockWatch.Alarm()),
            Module->Remote.Active());
}

void FStationSet::Start(FFactoryGame& Game,FRobot* TypeA)
{
    G=&Game;
    Pilot=TypeA;
    for (TActorIterator<AFactoryStation> It(G->World);It;++It) Add(*It);
}

void FStationSet::Add(AFactoryStation* Station)
{
    if (!G || !IsValid(Station) || Station->System()) return;
    Station->Install(*G,Pilot);
    Units.AddUnique(Station);
}

bool FStationSet::Driving() const
{
    for (const auto& Unit:Units)
        if (Unit.IsValid() && Unit->Driving) return true;
    return false;
}

bool FStationSet::Impact(AActor* Hit)
{
    for (const auto& Unit:Units)
        if (Unit.IsValid() && Unit->StrikeCamera(Hit)) return true;
    return false;
}

void FStationSet::Reset()
{
    const auto Current=Units;
    for (const auto& Unit:Current)
        if (Unit.IsValid()) Unit->ResetStation();
}

void FStationSet::End()
{
    for (const auto& Unit:Units)
        if (Unit.IsValid()) Unit->Uninstall();
    Units.Reset();
    G=nullptr;
    Pilot=nullptr;
}

void FStationSet::Update(double Dt,bool Allow,bool Concealed)
{
    if (!G || Units.IsEmpty()) return;
    Units.RemoveAll([](const auto& Unit){return !Unit.IsValid() || !Unit->System();});
    // A Blueprint callback can install another instrument during this pass.
    const int Count=Units.Num();
    bool Free=Allow && !Driving();
    for (int I=0;I<Count;++I)
        if (auto* Unit=Units[I].Get())
        {
            Unit->Step(*G,Pilot,Dt,Free,Concealed);
            if (Unit->Driving) Free=false;
        }
}
