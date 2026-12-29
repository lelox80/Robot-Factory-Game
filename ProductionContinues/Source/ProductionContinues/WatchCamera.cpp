#include "WatchCamera.h"
#include "FactoryGame.h"
#include "LabSurface.h"
#include "Components/PointLightComponent.h"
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
constexpr double CatchTime=.40, SettleTime=5.;
const FVector Socket(-24,10,-4);
const FLinearColor Sheath(.024f,.024f,.018f), Stripe(.61f,.29f,.038f);
}

void FWatchCamera::Setup(FFactoryGame& Game, FVector Origin, FRotator Facing)
{
    G = &Game;
    Home = Origin;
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
    auto* Swivel=Build(Pivot,{17,33,17},Facing,Metal,false);
    Anchor=Pivot+Facing.RotateVector({0,17,0});
    Leads.Init(Game,Anchor,FRotator::ZeroRotator);
    auto* Arc=NewObject<UPointLightComponent>(Swivel,NAME_None,RF_Transient);
    Arc->SetMobility(EComponentMobility::Movable);
    Arc->SetCastShadows(false);
    Arc->bUseInverseSquaredFalloff=false;
    Arc->SetAttenuationRadius(147);
    Arc->SetLightColor({.67f,.83f,1.f});
    Arc->SetIntensity(0);
    Arc->SetWorldLocation(Anchor+Facing.RotateVector({0,7,-9}));
    Arc->RegisterComponent();
    Flash=Arc;
    auto Part = [&](FVector Local, FVector Size, UMaterialInterface* Material, bool Solid=false, double Roll=0.)
    {
        const FRotator Angle(Facing.Pitch,Facing.Yaw,Facing.Roll+Roll);
        auto* Piece=Build(Origin+Facing.RotateVector(Local),Size,Angle,Material,Solid);
        if (!Housing.IsEmpty()) Piece->AttachToActor(Housing[0].Get(),FAttachmentTransformRules::KeepWorldTransform);
        Housing.Add(Piece);
        return Piece;
    };
    Part({0,0,0},{42,28,24},Enamel,true)->Tags.Add("Sensor.CCTV");
    Part({-20,0,0},{6,28.5,24.5},Metal);
    Part(Socket,{5,6,6},Brass);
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
    FallTime=0;
    PoseDamage();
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
            PoseDamage();
            return true;
        }
    return false;
}

FVector FWatchCamera::BodyCenter() const
{
    return !Housing.IsEmpty() && Housing[0].IsValid() ? Housing[0]->GetActorLocation() : Home;
}

bool FWatchCamera::Dangling() const
{
    return bDamaged && FallTime>=CatchTime && !Housing.IsEmpty() && Housing[0].IsValid();
}

void FWatchCamera::PoseDamage()
{
    if (Housing.IsEmpty() || !Housing[0].IsValid()) return;
    const FVector Across=FRotator(0,Aim.Yaw,0).RotateVector(FVector::RightVector);
    const FVector Up=FVector::UpVector;
    const double T=FMath::Max(0.,FallTime-CatchTime);
    const double Fall=FMath::Min(1.,FallTime/CatchTime);
    const double Damping=FMath::Exp(-1.06*T)*(1.-FMath::SmoothStep(4.,SettleTime,T+CatchTime));
    // Swing about the fixed swivel. Gravity acts in world space even on rolled mounts.
    const double Swing=.29*FMath::Cos(3.45*T)*Damping;
    const FVector Down=Across*FMath::Sin(Swing)-Up*FMath::Cos(Swing);
    const FQuat Rest=Aim.Quaternion();
    const FQuat Hang=FQuat::FindBetweenNormals(Rest.RotateVector(Socket.GetSafeNormal()),-Down)*Rest;
    const FQuat Twist(Down,.47*FMath::Sin(T*6.)*Damping);
    const FQuat Head=FQuat::Slerp(Rest,Twist*Hang,Fall*Fall);
    // A brief elastic rebound as the service loop takes the weight of the head.
    const double Reach=56.+Socket.Size()-5.*FMath::Sin(20.*T)*FMath::Exp(-6.*T);
    const FVector Center=FMath::Lerp(Home,Anchor+Down*Reach,Fall*Fall);
    Housing[0]->SetActorLocationAndRotation(Center,Head);

    Leads.ResetPieces();
    const FVector End=Center+Head.RotateVector(Socket)-Anchor;
    const FVector Bow=(Aim.RotateVector(FVector::RightVector)-Up).GetSafeNormal();
    const double Slack=FMath::Sqrt(FMath::Max(0.,56.*56.-End.SizeSquared()));
    FVector Last=FVector::ZeroVector;
    for (int I=1;I<=10;++I)
    {
        const double U=I*.1;
        const FVector Next=End*U+Bow*(Slack*1.77*U*(1.-U));
        const FVector Overlap=(Next-Last).GetSafeNormal()*.22;
        Leads.Rod(Last-Overlap,Next+Overlap,I==1 || I==10?2.45:1.85,I==2 || I==3 || I==9?Stripe:Sheath);
        Last=Next;
    }

    LiveSparks=0;
    const bool Arcing=bDamaged && FallTime<.56;
    if (Flash.IsValid())
    {
        const double Pulse=FMath::Exp(-17.*FallTime)+.62*FMath::Exp(-FMath::Abs(FallTime-.14)*35.);
        Flash->SetIntensity(Arcing?float(16.*Pulse):0.f);
    }
    if (!Arcing) return;
    // Two short, repeatable sprays from the sheared contact, with incandescent tails.
    FRandomStream Spray(721);
    for (int I=0;I<24;++I)
    {
        const double Age=FallTime-(I<16?0.:.14);
        const double Life=.23+.19*Spray.FRand();
        const FVector Velocity=Spray.VRand()*208.+Aim.RotateVector({71,84,20});
        if (Age<0 || Age>=Life) continue;
        const FVector Tip=Velocity*Age-Up*(490.*Age*Age);
        const FVector Trail=(Velocity-Up*(980.*Age))*(.044*(1.-Age/Life));
        const double Width=1.48-.94*Age/Life;
        Leads.Glow(Tip-Trail*.5,{Trail.Size(),Width,Width},
            Age<Life*.72?TEXT("/Game/Factory/M_Filament"):TEXT("/Game/Factory/M_Stop"),Trail.Rotation());
        ++LiveSparks;
    }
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
    if (bDamaged && FallTime<SettleTime)
    {
        FallTime=FMath::Min(SettleTime,FallTime+Dt);
        PoseDamage();
    }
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
