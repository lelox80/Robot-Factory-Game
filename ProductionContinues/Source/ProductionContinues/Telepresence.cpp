#include "Telepresence.h"
#include "LabSurface.h"
#include "FactoryGame.h"
#include "Robot.h"
#include "Camera/CameraActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor Tyre(.023f,.024f,.018f), Paint(.62f,.34f,.06f), Metal(.13f,.15f,.14f);
}

void FTelepresence::Setup(FFactoryGame& Game,FVector Dock,FVector Relay,FRobot* Pilot)
{
    G=&Game;
    Guard=Pilot;
    Home=Dock;
    Switch=Relay;
    Sensor=G->World->SpawnActor<ACameraActor>();
    if (G->Stations.Owner) Sensor->SetOwner(G->Stations.Owner);
    Sensor->Tags.Add("WorkshopSystemFixture");
    Sensor->GetCameraComponent()->FieldOfView=88;
    Sensor->GetCameraComponent()->bConstrainAspectRatio=false;
    auto* Optics=G->Asset<UMaterialInterface>(TEXT("/Game/Lens/M_RobotOptics"));
    Sensor->GetCameraComponent()->AddOrUpdateBlendable(Optics,1);
    Chassis=Lab::Box(*G,{}, {44,32,14},{},nullptr);
    Lab::Tint(Chassis,Paint);
    auto Part=[&](FVector P,FVector D,FLinearColor Color)
    {
        auto* A=Lab::Box(*G,P,D,{},nullptr);
        Lab::Tint(A,Color);
        A->AttachToActor(Chassis,FAttachmentTransformRules::KeepWorldTransform);
    };
    for (double Side:{-1.,1.})
    {
        Part({0,Side*19,-3},{49,9,20},Tyre);
        for (int I=-2;I<=2;++I) Part({I*9.,Side*24,-3},{6,2,12},Metal);
        Part({21,Side*12,6},{5,7,5},Metal);
    }
    Part({-4,0,10},{26,24,8},Metal);
    Part({6,0,17},{15,16,10},Paint);
    Part({14,0,17},{3,11,7},Tyre);
    RelayFacing=FRotator(0,(Switch-Home).Rotation().Yaw-90.,0);
    auto At=[&](FVector Offset){ return Switch+RelayFacing.RotateVector(Offset); };
    // The breaker is only accessible from below the intake.
    auto* Back=Lab::Box(*G,At({0,13,5}),{100,18,89},RelayFacing,nullptr,true);
    Lab::Tint(Back,Metal);
    for (double Side:{-1.,1.})
    {
        auto* Frame=Lab::Box(*G,At({Side*33,0,0}),{9,9,72},RelayFacing,nullptr);
        Lab::Tint(Frame,Paint);
        for (int I=-1;I<=1;++I)
            Lab::Tint(Lab::Box(*G,At({Side*33,-5,I*19.}),{10,1,7},{0,RelayFacing.Yaw,22},nullptr),Tyre);
    }
    Lever=Lab::Box(*G,Switch,{34,10,9},RelayFacing,nullptr);
    Lab::Tint(Lever,Paint);
    Lamp=Lab::Box(*G,At({0,-4,20}),{42,6,6},RelayFacing,nullptr);
    Lab::Tint(Lab::Box(*G,At({0,0,0}),{13,6,31},RelayFacing,nullptr),Tyre);
    for (double Side:{-1.,1.})
    {
        Lab::Tint(Lab::Box(*G,At({Side*18,-1,0}),{3,5,30},RelayFacing,nullptr),Metal*.5f);
        for (double Level:{-11.,0.,11.})
            Lab::Tint(Lab::Box(*G,At({Side*23,-3,Level}),{6,4,2},RelayFacing,nullptr),Paint);
    }
    Reset();
}

void FTelepresence::SetRelay(bool State)
{
    Tripped=State;
    Lever->SetActorLocation(Switch+RelayFacing.RotateVector({0,-6,State?11.:-11.}));
    Lamp->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(
        State?TEXT("/Game/Factory/M_Status"):TEXT("/Game/Factory/M_Stop")));
}

void FTelepresence::Reset()
{
    if (!G) return;
    Disconnect();
    Route.Reset();
    ReturnDelay=0;
    SelectGuard=Guard!=nullptr;
    Position=Home;
    Rotation=(Switch-Home).Rotation();
    Rotation.Pitch=0;
    SetRelay(false);
    Pose();
}

void FTelepresence::Pose()
{
    Chassis->SetActorLocationAndRotation(Position,FRotator(0,Rotation.Yaw,0));
    if (TypeA()) return;
    Sensor->SetActorLocationAndRotation(Position+FVector(0,0,21)+FRotator(0,Rotation.Yaw,0).Vector()*18.,Rotation);
}

void FTelepresence::Connect()
{
    if (Live || !G) return;
    if (TypeA())
    {
        if (!Guard->TakeControl()) return;
        PilotView=Guard->SensorTransform().Rotator();
        PilotView.Pitch=0;
        Sensor->SetActorLocationAndRotation(Guard->SensorTransform().GetLocation(),PilotView);
    }
    Live=true;
    G->Movement->StopMovementImmediately();
    G->Player->SetIgnoreMoveInput(true);
    G->Player->SetIgnoreLookInput(true);
    G->Player->SetViewTarget(Sensor);
    G->NoiseRadius=0;
    G->Prompt({});
    G->Sound("Relay",.55f);
    if (G->World->GetGameViewport() && FApp::CanEverRender())
    {
        Overlay=SNew(SBox).Visibility(EVisibility::HitTestInvisible)
            .HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(15)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.005f,.016f,.015f,.95f)).Padding(FMargin(18,9))
                [SAssignNew(Readout,STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",12))]];
        G->World->GetGameViewport()->AddViewportWidgetContent(Overlay.ToSharedRef());
    }
    Drive(0,false);
}

void FTelepresence::Disconnect(bool Shutdown)
{
    if (!Live) return;
    Live=false;
    if (TypeA()) Guard->ReleaseControl();
    else ReturnDelay=.7;
    if (Overlay && IsValid(G->World) && G->World->GetGameViewport())
        G->World->GetGameViewport()->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Overlay.Reset();
    Readout.Reset();
    if (!IsValid(G->Player)) return;
    if (!Shutdown && IsValid(G->Pawn)) G->Player->SetViewTarget(G->Pawn);
    G->Player->SetIgnoreLookInput(false);
    G->Player->SetIgnoreMoveInput(false);
    if (!Shutdown) G->Sound("Relay",.32f,.78f);
}

bool FTelepresence::HasOptics() const
{
    return Sensor && Sensor->GetCameraComponent()->PostProcessSettings.WeightedBlendables.Array.ContainsByPredicate(
        [](const FWeightedBlendable& B){ return B.Object && B.Object->GetFName()==TEXT("M_RobotOptics") && B.Weight>0; });
}

bool FTelepresence::Select(bool SelectTypeA)
{
    if (Live || (SelectTypeA && !Guard)) return false;
    SelectGuard=SelectTypeA;
    Standby(0);
    return true;
}

void FTelepresence::Standby(double Dt)
{
    if (!G) return;
    if (Returning()) ReturnToDock(Dt);
    if (!Live && TypeA()) Sensor->SetActorTransform(Guard->SensorTransform());
    else if (!Live) Pose();
}

bool FTelepresence::Shift(FVector End)
{
    if (FVector::Dist2D(End,Switch)<79. && FVector::Dist2D(End,Switch)<FVector::Dist2D(Position,Switch)) return false;
    if (FVector::DistSquared2D(End,Home)>700.*700.) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CrawlerSweep),false,G->Pawn);
    const FVector Lift(0,0,8);
    if (G->World->SweepTestByChannel(Position+Lift,End+Lift,FQuat::Identity,ECC_Visibility,
          FCollisionShape::MakeBox(FVector(24,24,18)),Query)) return false;
    Position=End;
    return true;
}

void FTelepresence::ReturnToDock(double Dt)
{
    ReturnDelay-=Dt;
    if (ReturnDelay>0 || Dt<=0) return;
    // Retrace the safe route instead of crossing the duct walls on a straight line.
    const FVector Gap=Route.Last()-Position;
    const double Step=Dt*104.;
    const bool Reached=Gap.Size()<=Step;
    if (!Shift(Reached?Route.Last():Position+Gap.GetSafeNormal()*Step)) return;
    if (Reached) Route.Pop();
    Rotation=Route.IsEmpty()?(Switch-Home).Rotation():Gap.Rotation();
    Rotation.Pitch=0;
    Pose();
}

void FTelepresence::Drive(double Dt,bool Threat)
{
    if (G->Hit(EKeys::R) || G->Hit(EKeys::F1) || G->bOpen || (TypeA() && !Guard->Controlled())) { Disconnect(); return; }
    float DX,DY;
    G->Player->GetInputMouseDelta(DX,DY);
    auto Down=[&](FKey Key){ return G->Held.Contains(Key)?1.:0.; };
    const FVector2D Local=FVector2D(Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A)).GetSafeNormal();
    FString Status;
    if (TypeA())
    {
        PilotView.Yaw=FRotator::NormalizeAxis(PilotView.Yaw+DX*.18);
        PilotView.Pitch=FMath::Clamp(PilotView.Pitch+DY*.18,-60.,60.);
        Guard->Pilot(Dt,Local,PilotView.Yaw);
        Sensor->SetActorLocationAndRotation(Guard->SensorTransform().GetLocation(),PilotView);
        Status=TEXT("TYPE A    /    MANUAL     |     WASD  Move     Mouse  Look     R  Return to AI");
    }
    else
    {
        Rotation.Yaw=FRotator::NormalizeAxis(Rotation.Yaw+DX*.18);
        Rotation.Pitch=FMath::Clamp(Rotation.Pitch+DY*.18,-50.,62.);
        const FVector Move=FRotator(0,Rotation.Yaw,0).RotateVector(FVector(Local,0))*Dt*155.;
        for (const FVector& Delta:{FVector(Move.X,0,0),FVector(0,Move.Y,0)})
        {
            if (Delta.IsNearlyZero()) continue;
            const FVector Previous=Position;
            if (Shift(Position+Delta) && (Route.IsEmpty() || FVector::DistSquared2D(Route.Last(),Previous)>16.))
                Route.Add(Previous);
        }
        Pose();
        const FVector Gap=Switch-Position;
        const bool Reached=Gap.Size2D()<105 && FVector::DotProduct(Rotation.Vector(),Gap.GetSafeNormal2D())>.45
            && !G->World->LineTraceTestByChannel(Sensor->GetActorLocation(),Lever->GetActorLocation(),ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(RelayCheck),false,G->Pawn));
        if (Reached && !Tripped && G->Hit(EKeys::E))
        {
            SetRelay(true);
            G->Sound("Relay",.85f,.74f);
        }
        const FString Job=Tripped?TEXT("RELAY ONLINE"):Reached?TEXT("[E] RESET RELAY"):
            FString::Printf(TEXT("REACH RELAY   %.1f m"),Gap.Size2D()/100.);
        Status=FString::Printf(TEXT("R04    /    %s      |      WASD  Drive     Mouse  Look     R  Return"),*Job);
    }
    if (!Readout) return;
    if (Threat) Status+=TEXT("      |      OPERATOR AT RISK");
    if (Readout->GetText().ToString()!=Status)
    {
        Readout->SetText(FText::FromString(Status));
        Readout->SetColorAndOpacity(Threat?FLinearColor(1,.38f,.06f):FLinearColor(.97f,.72f,.31f));
    }
}
