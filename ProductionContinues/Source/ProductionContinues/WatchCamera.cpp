#include "WatchCamera.h"
#include "FactoryGame.h"
#include "LabSurface.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr float HorizontalFov = 78.f;
constexpr int FeedWidth = 320, FeedHeight = 240;
constexpr double SightRange = 1150.;
constexpr const TCHAR* Paint = TEXT("/Game/Kits/Terminal/M_BenchEnamel");
}

void FWatchCamera::Setup(FFactoryGame& Game, FVector Origin, FRotator Facing)
{
    G = &Game;
    Aim = Facing;
    Lens = Origin + Facing.Vector()*37.;
    // Reuse a handful of lacquer colours across the housing, sleeve and visor.
    auto* Base = Game.Asset<UMaterialInterface>(Paint);
    if (!Base) return;
    auto Finish = [&](FLinearColor Shade)
    {
        auto* Material = UMaterialInstanceDynamic::Create(Base, Game.World);
        Material->SetVectorParameterValue(TEXT("Color"), Shade);
        return Material;
    };
    auto* Enamel = Finish({.36f,.33f,.23f});
    auto* Metal = Finish({.090f,.106f,.095f});
    auto* Rubber = Finish({.011f,.016f,.017f});
    auto* Brass = Finish({.56f,.25f,.034f});
    auto Build = [&](FVector At, FVector Size, FRotator Angle, UMaterialInterface* Material, bool Solid)
    {
        auto* Actor = Lab::Box(Game, At, Size, Angle, nullptr, Solid);
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMaterial(0, Material);
        if (Solid)
        {
            Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
            Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        }
        Housing.Add(Actor);
        return Actor;
    };

    // Bolt the swivel to the first solid wall behind the fixture. The mount
    // does not count as a camera hit and cannot absorb a projectile.
    const FVector Pivot = Origin - Facing.Vector()*12.;
    const FVector Rear = -Facing.Vector().GetSafeNormal2D();
    FHitResult Contact;
    const FCollisionQueryParams Trace(SCENE_QUERY_STAT(WatchMount),false,Game.Pawn);
    if (!Rear.IsNearlyZero() &&
        Game.World->LineTraceSingleByChannel(Contact,Pivot,Pivot+Rear*250.,ECC_Visibility,Trace))
    {
        const FVector Wall = Contact.ImpactPoint;
        Build(Wall-Rear*2.,{4,24,32},Contact.ImpactNormal.Rotation(),Metal,false);
        Build((Pivot+Wall)*.5,{FVector::Dist(Pivot,Wall),8,9},Rear.Rotation(),Metal,false);
    }
    else
    {
        const double Rise = Game.World->LineTraceSingleByChannel(Contact,Pivot,Pivot+FVector(0,0,500),
            ECC_Visibility,Trace) ? Contact.Distance : 310.;
        Build(Pivot+FVector(0,0,Rise*.5),{8,8,Rise},FRotator::ZeroRotator,Metal,false);
    }
    Build(Pivot,{17,33,17},Facing,Metal,false);
    auto Part = [&](FVector Local, FVector Size, UMaterialInterface* Material, bool Solid=false, double Roll=0.)
    {
        const FRotator Angle(Facing.Pitch,Facing.Yaw,Facing.Roll+Roll);
        return Build(Origin+Facing.RotateVector(Local),Size,Angle,Material,Solid);
    };
    Part({0,0,0},{42,28,24},Enamel,true);
    Part({-20,0,0},{6,28.5,24.5},Metal);
    Part({5,0,13},{57,34,3},Enamel,true);
    Part({22,0,0},{4,27,23},Rubber,true);
    for (double Side : {-1.,1.})
    {
        Part({6,Side*16,9},{54,2,6},Enamel);
        Part({6,Side*14,-7},{29,1,3},Brass);
        Part({-11,Side*14,1},{5,1,13},Rubber);
    }
    // A stepped octagonal iris retains a readable silhouette at 240 lines.
    for (double Roll : {0.,45.})
    {
        Part({26,0,0},{7,15,15},Metal,true,Roll);
        Part({30,0,0},{6,12,12},Rubber,true,Roll);
        Part({33,0,0},{2,8,8},Metal,false,Roll);
    }
    Lamp = Part({34.5,0,0},{2,5,5},Rubber);
    Reset();
}

void FWatchCamera::Reset()
{
    bDamaged = false;
    SetPower(true);
}

void FWatchCamera::SetPower(bool Power)
{
    bPowered = Power;
    Charge = FeedDelay = 0;
    bAlarm = false;
    RefreshLamp();
}

void FWatchCamera::Toggle()
{
    if (!bDamaged) SetPower(!bPowered);
}

void FWatchCamera::Supply(bool Connected)
{
    if (bSupplied==Connected) return;
    bSupplied=Connected;
    SetPower(bPowered);
}

bool FWatchCamera::Impact(AActor* Hit)
{
    if (!Hit || bDamaged) return false;
    for (const auto& Piece : Housing)
        if (Piece.Get() == Hit)
        {
            bDamaged = true;
            SetPower(false);
            return true;
        }
    return false;
}

void FWatchCamera::RefreshLamp()
{
    const int State = !Enabled() ? 0 : bAlarm ? 3 : Charge > 0 ? 2 : 1;
    if (State == LampState || !Lamp.IsValid()) return;
    LampState = State;
    Lamp->SetActorHiddenInGame(!State);
    if (State)
    {
        const TCHAR* Path = State==3 ? TEXT("/Game/Factory/M_Stop") :
            State==2 ? TEXT("/Game/Factory/M_Filament") : TEXT("/Game/Factory/M_Status");
        Lamp->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(Path));
    }
}

bool FWatchCamera::CanSee(FVector Target) const
{
    const FVector Delta = Target-Lens;
    if (Delta.SizeSquared() > SightRange*SightRange) return false;
    // Use the physical camera's rectangular frustum, including its vertical crop.
    const FVector View = Aim.UnrotateVector(Delta);
    const double HalfWidth = View.X*FMath::Tan(FMath::DegreesToRadians(HorizontalFov*.5));
    if (View.X<=0 || FMath::Abs(View.Y)>HalfWidth ||
        FMath::Abs(View.Z)>HalfWidth*FeedHeight/FeedWidth) return false;
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(WatchSight),false,G->Pawn);
    return !G->World->LineTraceTestByChannel(Lens,Target,ECC_Visibility,Trace);
}

USceneCaptureComponent2D* Lab::VideoFeed(FFactoryGame* G,FVector Lens,FRotator Aim)
{
    // The world owns the capture actor, and its component holds the render target.
    auto* Actor = G->World->SpawnActor<ASceneCapture2D>(Lens,Aim);
    if (!Actor) return nullptr;
    if (G->Stations.Owner) Actor->SetOwner(G->Stations.Owner);
    Actor->Tags.Add("WorkshopSystemFixture");
    auto* Camera = Actor->GetCaptureComponent2D();
    Camera->bCaptureEveryFrame = false;
    Camera->bCaptureOnMovement = false;
    Camera->FOVAngle = HorizontalFov;
    Camera->CaptureSource = SCS_FinalColorLDR;
    Camera->TextureTarget = UKismetRenderingLibrary::CreateRenderTarget2D(G->World,FeedWidth,FeedHeight,RTF_RGBA8);
    Camera->MaxViewDistanceOverride = 2500.f;
    Camera->LODDistanceFactor = 1.8f;
    Camera->PostProcessSettings.bOverride_ColorSaturation = true;
    Camera->PostProcessSettings.ColorSaturation = FVector4(1.,1.,1.,.18);
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = 3.35f;
    Camera->PostProcessSettings.bOverride_ColorGamma = true;
    Camera->PostProcessSettings.ColorGamma = FVector4(1.,1.,1.,1.35);
    for (const FName Key : {FName("Aim"),FName("Hint"),FName("Menu")})
        if (auto* Indicator = G->Bindings().FindRef(Key)) Camera->HideActorComponents(Indicator);
    for (const auto& Arc : G->Field.Segments)
        if (Arc.IsValid()) Camera->HideActorComponents(Arc.Get());
    for (TActorIterator<AStaticMeshActor> It(G->World); It; ++It)
        if (It->ActorHasTag("LabGlass")) Camera->HideActorComponents(*It);
    return Camera;
}

void FWatchCamera::OpenFeed()
{
    auto* Camera=Lab::VideoFeed(G,Lens,Aim);
    if (!Camera) return;
    for (const auto& Piece : Housing)
        if (Piece.IsValid()) Camera->HideActorComponents(Piece.Get());
    Sensor=Camera;
}

UTextureRenderTarget2D* FWatchCamera::Feed() const
{
    return Enabled() && Sensor.IsValid() ? Sensor->TextureTarget.Get() : nullptr;
}

void FWatchCamera::Update(double Dt, bool Concealed, bool ShowFeed)
{
    if (!G || !Enabled()) return;
    const bool Visible = !Concealed && (CanSee(G->Pawn->GetPawnViewLocation()) ||
        CanSee(G->Pawn->GetActorLocation()));
    Charge = FMath::Clamp(Charge+Dt*(Visible ? 1./1.2 : -1./2.0),0.,1.);
    if (Charge>=1.-UE_SMALL_NUMBER) { Charge=1.; bAlarm=true; }
    if (Charge<=UE_SMALL_NUMBER) { Charge=0.; bAlarm=false; }
    RefreshLamp();
    if (!ShowFeed || !FApp::CanEverRender())
    {
        FeedDelay = 0;
        return;
    }
    FeedDelay -= Dt;
    if (FeedDelay>0) return;
    FeedDelay = .125;
    if (!Sensor.IsValid()) OpenFeed();
    if (Feed()) Sensor->CaptureScene();
}
