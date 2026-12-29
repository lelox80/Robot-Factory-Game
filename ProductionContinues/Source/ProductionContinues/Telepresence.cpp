#include "Telepresence.h"
#include "LabSurface.h"
#include "FactoryGame.h"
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

void FTelepresence::Setup(FFactoryGame& Game,FVector Dock,FVector Relay)
{
    G=&Game;
    Home=Dock;
    Switch=Relay;
    Sensor=G->World->SpawnActor<ACameraActor>();
    Sensor->Tags.Add("WorkshopSystemFixture");
    Sensor->GetCameraComponent()->FieldOfView=88;
    Sensor->GetCameraComponent()->bConstrainAspectRatio=false;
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
    // The breaker is only accessible from below the intake.
    auto* Back=Lab::Box(*G,Switch+FVector(0,13,5),{100,18,89},{},nullptr,true);
    Lab::Tint(Back,Metal);
    for (double Side:{-1.,1.})
    {
        auto* Frame=Lab::Box(*G,Switch+FVector(Side*33,0,0),{9,9,72},{},nullptr);
        Lab::Tint(Frame,Paint);
        for (int I=-1;I<=1;++I)
            Lab::Tint(Lab::Box(*G,Switch+FVector(Side*33,-5,I*19.),{10,1,7},{0,0,22},nullptr),Tyre);
    }
    Lever=Lab::Box(*G,Switch,{34,10,9},{},nullptr);
    Lab::Tint(Lever,Paint);
    Lamp=Lab::Box(*G,Switch+FVector(0,-4,20),{42,6,6},{},nullptr);
    Lab::Tint(Lab::Box(*G,Switch+FVector(0,0,0),{13,6,31},{},nullptr),Tyre);
    for (double Side:{-1.,1.})
    {
        Lab::Tint(Lab::Box(*G,Switch+FVector(Side*18,-1,0),{3,5,30},{},nullptr),Metal*.5f);
        for (double Level:{-11.,0.,11.})
            Lab::Tint(Lab::Box(*G,Switch+FVector(Side*23,-3,Level),{6,4,2},{},nullptr),Paint);
    }
    Reset();
}

void FTelepresence::SetRelay(bool State)
{
    Tripped=State;
    Lever->SetActorLocation(Switch+FVector(0,-6,State?11:-11));
    Lamp->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(
        State?TEXT("/Game/Factory/M_Status"):TEXT("/Game/Factory/M_Stop")));
}

void FTelepresence::Reset()
{
    if (!G) return;
    Disconnect();
    Position=Home;
    Rotation=(Switch-Home).Rotation();
    Rotation.Pitch=0;
    SetRelay(false);
    Pose();
}

void FTelepresence::Pose()
{
    Chassis->SetActorLocationAndRotation(Position,FRotator(0,Rotation.Yaw,0));
    Sensor->SetActorLocationAndRotation(Position+FVector(0,0,21)+FRotator(0,Rotation.Yaw,0).Vector()*18.,Rotation);
}

void FTelepresence::Connect()
{
    if (Live || !G) return;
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

void FTelepresence::Drive(double Dt,bool Threat)
{
    if (G->Hit(EKeys::R) || G->bOpen) { Disconnect(); return; }
    float DX,DY;
    G->Player->GetInputMouseDelta(DX,DY);
    Rotation.Yaw+=DX*.18;
    Rotation.Pitch=FMath::Clamp(Rotation.Pitch+DY*.18,-50.,62.);
    auto Down=[&](FKey Key){ return G->Held.Contains(Key)?1.:0.; };
    const FVector Local(Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),0);
    const FVector Move=FRotator(0,Rotation.Yaw,0).RotateVector(Local.GetSafeNormal())*Dt*155.;
    // Sweep each axis to slide along the duct. The cable limits travel to seven metres.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CrawlerSweep),false,G->Pawn);
    for (FVector Delta:{FVector(Move.X,0,0),FVector(0,Move.Y,0)})
    {
        if (Delta.IsNearlyZero()) continue;
        const FVector End=Position+Delta;
        // The mechanical dock stops short of the panel so the forward lens can see the switch.
        if (FVector::Dist2D(End,Switch)<79. && FVector::Dist2D(End,Switch)<FVector::Dist2D(Position,Switch)) continue;
        FHitResult Hit;
        if (FVector::DistSquared2D(End,Home)>700.*700.) continue;
        const FVector Lift(0,0,8);
        if (!G->World->SweepSingleByChannel(Hit,Position+Lift,End+Lift,FQuat::Identity,ECC_Visibility,
              FCollisionShape::MakeBox(FVector(24,24,18)),Query)) Position=End;
    }
    Pose();
    Sensor->GetCameraComponent()->PostProcessSettings=G->Camera->PostProcessSettings;
    const FVector Gap=Switch-Position;
    const bool Reached=Gap.Size2D()<105 && Gap.Y>0 && FVector::DotProduct(Rotation.Vector(),Gap.GetSafeNormal2D())>.45
        && !G->World->LineTraceTestByChannel(Sensor->GetActorLocation(),Lever->GetActorLocation(),ECC_Visibility,Query);
    if (Reached && !Tripped && G->Hit(EKeys::E))
    {
        SetRelay(true);
        G->Sound("Relay",.85f,.74f);
    }
    if (!Readout) return;
    const FString Job=Tripped?TEXT("SUPPLY LOCKER OPEN"):Reached?TEXT("[E] RESET RELAY"):
        FString::Printf(TEXT("REACH RED RELAY   %.1f m"),Gap.Size2D()/100.);
    const FString Status=FString::Printf(TEXT("R04    /    %s      |      WASD  Drive     Mouse  Look     R  Return%s"),
        *Job,Threat?TEXT("      |      OPERATOR AT RISK"):TEXT(""));
    if (Readout->GetText().ToString()!=Status)
    {
        Readout->SetText(FText::FromString(Status));
        Readout->SetColorAndOpacity(Threat?FLinearColor(1,.38f,.06f):FLinearColor(.42f,1,.69f));
    }
}
