#include "OpeningSentinel.h"

#include "FactoryGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundAttenuation.h"

constexpr double SentinelEyeHeight = 162.;
constexpr double SentinelMeleeHeight = 75.;

// Share only immutable, local-space animation samples across instances. Materials,
// sound assets and component lifetimes remain bound to the owning game/world.
struct FOpeningMotion
{
    using FPose = TArray<FTransform>;
    TArray<FString> Joints;
    TArray<FPose> Walk, Run, Swing;
    double WalkStride = 0, RunStride = 0;
    int32 Contact = 0;

    bool Read(const TCHAR* File, TArray<FPose>& Out, double* Stride)
    {
        FString Text;
        TSharedPtr<FJsonObject> Root;
        const FString Path = FPaths::ProjectContentDir() / TEXT("RobotMotion") / File;
        if (!FFileHelper::LoadFileToString(Text,*Path) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root)
            return false;

        const TArray<TSharedPtr<FJsonValue>>* Frames = nullptr;
        int32 First = 0, End = 0;
        if (Stride)
        {
            const TArray<TSharedPtr<FJsonValue>>* Cycles = nullptr;
            if (!Root->TryGetNumberField(TEXT("stride"),*Stride) || *Stride <= 0 ||
                !Root->TryGetArrayField(TEXT("cycles"),Cycles) || Cycles->IsEmpty() ||
                !Cycles->Last()->TryGetArray(Frames) || Frames->IsEmpty())
                return false;
            End = Frames->Num();
        }
        else
        {
            // Use one existing actuator blow, not the subsequent door traversal.
            const TArray<TSharedPtr<FJsonValue>>* Hits = nullptr;
            if (!Root->TryGetArrayField(TEXT("hits"),Hits) || Hits->IsEmpty() ||
                !Root->TryGetArrayField(TEXT("frames"),Frames))
                return false;
            const int32 Impact = int32((*Hits)[0]->AsNumber());
            First = FMath::Max(0, Impact-9);
            End = FMath::Min(Frames->Num(), Impact+8);
            Contact = Impact-First;
            if (Impact < 1 || Impact >= End) return false;
        }
        for (int32 N=First; N<End; ++N)
        {
            const TSharedPtr<FJsonObject> Object = (*Frames)[N]->AsObject();
            if (!Object) return false;
            if (Joints.IsEmpty())
                for (const auto& Pair : Object->Values) Joints.Add(FString(Pair.Key));
            if (Joints.IsEmpty()) return false;
            FPose& Pose = Out.AddDefaulted_GetRef();
            Pose.Reserve(Joints.Num());
            for (const FString& Joint : Joints)
            {
                const TArray<TSharedPtr<FJsonValue>>* Data = nullptr;
                if (!Object->TryGetArrayField(Joint,Data) || Data->Num()!=7) return false;
                double V[7];
                for (int32 I=0; I<7; ++I)
                    if (!(*Data)[I]->TryGetNumber(V[I])) return false;
                Pose.Emplace(FQuat(V[3],V[4],V[5],V[6]).GetNormalized(),FVector(V[0],V[1],V[2]));
            }
        }
        return !Out.IsEmpty();
    }
};

bool FOpeningSentinel::Setup(FFactoryGame& Game, AActor* Body, const TArray<FVector>& Route, bool bHunter)
{
    if (!IsValid(Body) || !Body->GetRootComponent() || !Game.World) return false;
    static TWeakPtr<const FOpeningMotion> Cache;
    Clips = Cache.Pin();
    if (!Clips)
    {
        auto Data = MakeShared<FOpeningMotion>();
        if (!Data->Read(TEXT("patrol.json"),Data->Walk,&Data->WalkStride) ||
            !Data->Read(TEXT("run.json"),Data->Run,&Data->RunStride) ||
            !Data->Read(TEXT("actuator.json"),Data->Swing,nullptr))
        {
            UE_LOG(LogTemp,Error,TEXT("Opening: invalid Type A motion data"));
            return false;
        }
        Clips = Data;
        Cache = Clips;
    }

    TArray<UStaticMesh*> Meshes;
    for (const FString& Name : Clips->Joints)
    {
        UStaticMesh* Mesh = Game.Asset<UStaticMesh>(TEXT("/Game/Breach/SM_A_")+Name);
        if (!Mesh) return false;
        // All links use the same floor pivot. Bend the two rigid assemblies
        // about their lower sockets, keeping boots, hips and knees planted.
        if (bHunter && (Name==TEXT("Spine") || Name==TEXT("Neck")))
        {
            const FBox Bounds = Mesh->GetBoundingBox();
            FVector& Pivot = Name==TEXT("Spine") ? WaistPivot : NeckPivot;
            Pivot = Bounds.GetCenter();
            Pivot.Z = Bounds.Min.Z;
        }
        Meshes.Add(Mesh);
    }
    Game.LoadSounds(TEXT("Breach"),{"Latch","Hammer_1"});
    for (int32 I=1; I<=4; ++I)
        Game.LoadSounds(TEXT("Breach"),{Factory::Indexed(TEXT("Metall_Gehen_"),I),
                                          Factory::Indexed(TEXT("Metall_Rennen_"),I)});
    G = &Game;
    Directional.Reset(NewObject<USoundAttenuation>(Game.World));
    Directional->Attenuation.bSpatialize=true;
    Directional->Attenuation.bAttenuate=false; // Sound() already applies the range curve.
    Marker = Body;
    bFast = bHunter;
    Home = Body->GetActorLocation();
    HomeYaw = Body->GetActorRotation().Yaw;
    Patrol = Route;
    if (Patrol.IsEmpty()) Patrol.Add(Home);
    Body->SetActorEnableCollision(false);
    Body->GetRootComponent()->SetVisibility(false,false);
    Body->SetActorHiddenInGame(false);

    if (Beam.IsValid()) Beam->DestroyComponent();
    if (Halo.IsValid()) Halo->DestroyComponent();
    if (Lens.IsValid()) Lens->DestroyComponent();
    for (auto& Part : Parts)
        if (Part.IsValid()) Part->DestroyComponent();
    Parts.Reset();
    for (UStaticMesh* Mesh : Meshes)
    {
        auto* Link = NewObject<UStaticMeshComponent>(Body,NAME_None,RF_Transient);
        Link->SetMobility(EComponentMobility::Movable);
        Link->SetupAttachment(Body->GetRootComponent());
        // Space and scale of a tiny editor locator must not shrink the rig.
        Link->SetAbsolute(true,true,true);
        Link->SetStaticMesh(Mesh);
        Link->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Link->SetGenerateOverlapEvents(false);
        Link->SetCanEverAffectNavigation(false);
        Link->RegisterComponent();
        Parts.Add(Link);
    }
    const int32 Head = Clips->Joints.IndexOfByKey(FString(TEXT("Head")));
    if (!Parts.IsValidIndex(Head) || !SetupOptics(Parts[Head].Get())) return false;
    Reset();
    return true;
}

bool FOpeningSentinel::SetupOptics(UStaticMeshComponent* Head)
{
    auto* Glass = G->Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube"));
    StandbyGlass = G->Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Status"));
    AlarmGlass = G->Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Stop"));
    if (!Head || !Glass || !StandbyGlass.IsValid() || !AlarmGlass.IsValid()) return false;

    // All Breach parts share the floor pivot. Fit a short luminous slit to
    // the front (+Y) of the actual head mesh and follow its animated pose.
    const FBox Box = Head->GetStaticMesh()->GetBoundingBox();
    const FVector Centre = Box.GetCenter();
    const FVector Eye(Centre.X,Box.Max.Y+.6,Centre.Z+Box.GetExtent().Z*.12);
    AActor* Owner = Head->GetOwner();
    Lens = NewObject<UStaticMeshComponent>(Owner,NAME_None,RF_Transient);
    Lens->SetMobility(EComponentMobility::Movable);
    Lens->SetupAttachment(Head);
    Lens->SetStaticMesh(Glass);
    Lens->SetRelativeLocation(Eye);
    Lens->SetRelativeScale3D(FVector(.112,.021,.032));
    Lens->SetMaterial(0,StandbyGlass.Get());
    Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Lens->SetGenerateOverlapEvents(false);
    Lens->SetCanEverAffectNavigation(false);
    Lens->SetCastShadow(false);
    Lens->SetVisibility(false);
    Lens->RegisterComponent();

    // Tiny local spill keeps the head legible when seen from the side.
    // Only the forward spotlight needs a dynamic shadow map.
    Halo = NewObject<UPointLightComponent>(Owner,NAME_None,RF_Transient);
    Halo->SetMobility(EComponentMobility::Movable);
    Halo->SetupAttachment(Head);
    Halo->SetRelativeLocation(Eye+FVector(0,3,-2));
    Halo->SetCastShadows(false);
    Halo->SetUseInverseSquaredFalloff(false);
    Halo->SetAttenuationRadius(24.f);
    Halo->SetIntensity(1.05f);
    Halo->SetVolumetricScatteringIntensity(0.f);
    Halo->SetIndirectLightingIntensity(0.f);
    Halo->SetVisibility(false);
    Halo->RegisterComponent();

    Beam = NewObject<USpotLightComponent>(Owner,NAME_None,RF_Transient);
    Beam->SetMobility(EComponentMobility::Movable);
    Beam->SetupAttachment(Head);
    Beam->SetAbsolute(true,true,true);
    Beam->SetCastShadows(true);
    Beam->SetCastVolumetricShadow(true);
    Beam->SetSourceRadius(1.4f);
    Beam->SetUseInverseSquaredFalloff(false);
    Beam->SetLightFalloffExponent(2.1f);
    Beam->SetAttenuationRadius(1390.f);
    Beam->SetInnerConeAngle(7.f);
    Beam->SetOuterConeAngle(19.f);
    Beam->SetVolumetricScatteringIntensity(2.35f);
    Beam->SetIndirectLightingIntensity(0.f);
    Beam->SetVisibility(false);
    Beam->RegisterComponent();
    return true;
}

bool FOpeningSentinel::HasSearchlight() const
{
    return Beam.IsValid() && Beam->IsRegistered() && Beam->IsVisible() &&
        Beam->CastShadows && Beam->bCastVolumetricShadow &&
        Lens.IsValid() && Lens->IsVisible() && Halo.IsValid() && Halo->IsRegistered();
}

void FOpeningSentinel::UpdateOptics(double WakePitch, double WakeYaw)
{
    if (!Beam.IsValid() || !Lens.IsValid() || !Halo.IsValid()) return;
    if (State==EState::Idle || (IsWaking() && WakeTime<.22))
    {
        Beam->SetVisibility(false);
        Halo->SetVisibility(false);
        Lens->SetVisibility(false);
        return;
    }

    // A cold sweep reaches the terminal, then the short red pursuit beam
    // takes over before the first step. No extra light or shadow caster.
    const bool Alert = IsChasing() || (IsWaking() && WakeTime>=1.72);
    UMaterialInterface* Glass = Alert ? AlarmGlass.Get() : StandbyGlass.Get();
    if (!Beam->IsVisible() || Lens->GetMaterial(0)!=Glass)
    {
        const FLinearColor Tint = Alert ? FLinearColor(1.f,.135f,.04f) : FLinearColor(.43f,.89f,1.f);
        Lens->SetMaterial(0,Glass);
        Beam->SetLightColor(Tint);
        const bool Sweep = IsWaking() && !Alert;
        Beam->SetAttenuationRadius(Sweep ? 2170.f : 1390.f);
        Beam->SetIntensity(Sweep ? 7.4f : (Alert ? 5.2f : 3.85f));
        Halo->SetLightColor(Tint);
    }

    // Stabilise aim independently of gait. Sweep in patrol, lock onto the
    // current heading in pursuit. The origin still follows the moving lens.
    const double T = G->Time*1.65+FMath::DegreesToRadians(HomeYaw);
    const double Scan = Alert ? 0. : 5.*FMath::Sin(T);
    const FRotator Aim = IsWaking() ? FRotator(-10.+WakePitch,Yaw+WakeYaw,0) :
        FRotator(Alert ? -10. : -14.+1.8*FMath::Sin(T*.73),Yaw+Scan,0);
    const FVector From = Feet+FVector(0,0,SentinelEyeHeight);
    const FVector Origin = Lens->GetComponentLocation()+Aim.Vector()*5.;
    FHitResult Hit;
    FCollisionQueryParams Query(NAME_None,false,G->Pawn);
    Query.AddIgnoredActor(Marker.Get());
    const bool Blocked = G->World->LineTraceSingleByChannel(Hit,From,Origin,ECC_Visibility,Query);
    const FVector Source = Blocked ? Hit.ImpactPoint+Hit.ImpactNormal*3. : Origin;
    Beam->SetWorldLocationAndRotation(Source,Aim);
    Beam->SetVisibility(!Hit.bStartPenetrating);
    // The local spill has no shadow map. Suppress it if a wall or rack cuts
    // into the small light volume, while retaining the shadowed search beam.
    const bool Occluded = Blocked || G->World->OverlapBlockingTestByChannel(
        Halo->GetComponentLocation(),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(24.f),Query);
    Halo->SetVisibility(!Occluded);
    Lens->SetVisibility(!Blocked);
}

void FOpeningSentinel::Reset()
{
    if (!Marker.IsValid()) return;
    Feet = Last = Goal = Home;
    Yaw = HomeYaw;
    Marker->SetActorLocationAndRotation(Home,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    Phase = Cooldown = Sense = StrideBlend = RunBlend = RenderIn = 0;
    SoundIndex = 0;
    Index = 0;
    Direction = 1;
    Stop();
}

void FOpeningSentinel::Stop()
{
    State = EState::Idle;
    bSeeing = bDirect = bConfirmed = false;
    Path.Reset();
    WakeTime = Memory = Stalled = Repath = StrideBlend = RunBlend = 0;
    Strike = -1;
    if (Marker.IsValid()) Pose();
}

void FOpeningSentinel::Activate(bool bAlert)
{
    if (!G || !Marker.IsValid() || IsWaking()) return;
    if (State == EState::Idle)
    {
        Sense = Repath = 0;
        if (bFast && bAlert && !G->bPeaceful)
        {
            // Remember only where the release was pressed. The player can
            // move or hide freely before normal perception starts.
            Last = G->Pawn->GetActorLocation()-FVector(0,0,G->Pawn->GetSimpleCollisionHalfHeight());
            State = EState::Waking;
            WakeTime = 0;
            if (!G->Sounds.Contains("Wake")) Sound("Latch",.97f,.77f);
            Pose();
            return;
        }
        State = EState::Patrol;
    }
    if (bAlert && !G->bPeaceful)
        Track(G->Pawn->GetActorLocation()-FVector(0,0,G->Pawn->GetSimpleCollisionHalfHeight()),true);
    UpdateOptics();
}

void FOpeningSentinel::Pose()
{
    // Breach exports face +Y. Blend by distance so different pursuit speeds
    // preserve a planted foot, then layer a short, readable strike over the pose.
    const FTransform Root(FRotator(0,Yaw-90,0),Feet+FVector(0,0,1));
    FTransform Torso, Head;
    double Pitch = 0., Scan = 0.;
    if (IsWaking())
    {
        // The support releases, the spine rises in two strokes and the head
        // sights the last known position. All offsets settle before pursuit.
        const double T = WakeTime;
        const double Drop = Factory::Smooth(T,.05,.33);
        const double Rise = .65*Factory::Smooth(T,.57,.91)+.35*Factory::Smooth(T,1.02,1.39);
        const double Focus = Factory::Smooth(T,1.04,1.48)-Factory::Smooth(T,1.86,2.32);
        const double Bend = -15.*(Drop-Rise);
        const double Tilt = -19.*(Drop-Factory::Smooth(T,.82,1.38))+6.*Focus;
        const double TargetYaw = FMath::FindDeltaAngleDegrees(Yaw,(Last-Feet).Rotation().Yaw);
        Scan = -12.*(Drop-Factory::Smooth(T,.79,1.34))+FMath::Clamp(TargetYaw,-45.,45.)*Focus;
        Pitch = Bend+Tilt;
        // The exported head faces local +Y. Rotation about +X raises it.
        const FQuat SpineTurn(FVector::ForwardVector,FMath::DegreesToRadians(Bend));
        const FQuat Look = FRotator(0,Scan,0).Quaternion() *
            FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Tilt));
        Torso = FTransform(SpineTurn,WaistPivot-SpineTurn.RotateVector(WaistPivot));
        Head = FTransform(Look,NeckPivot-Look.RotateVector(NeckPivot))*Torso;
    }
    const auto Sample = [this](const TArray<FOpeningMotion::FPose>& Cycle, int32 I)
    {
        const double Frame = Phase*Cycle.Num();
        const int32 A = int32(Frame)%Cycle.Num(), B = (A+1)%Cycle.Num();
        FTransform Result;
        Result.Blend(Cycle[A][I],Cycle[B][I],float(Frame-int32(Frame)));
        return Result;
    };
    for (int32 I=0; I<Parts.Num(); ++I)
    {
        auto* Part = Parts[I].Get();
        if (!Part) continue;
        FTransform Joint = FTransform::Identity;
        if (IsWaking())
        {
            const FString& Name = Clips->Joints[I];
            if (Name==TEXT("Head") || Name==TEXT("Neck")) Joint = Head;
            else if (Name.StartsWith(TEXT("Spine")) || Name.EndsWith(TEXT("Arm")) ||
                     Name.EndsWith(TEXT("Hand"))) Joint = Torso;
        }
        if (StrideBlend>0)
        {
            FTransform BodyPose = Sample(RunBlend>=1 ? Clips->Run : Clips->Walk,I);
            if (RunBlend>0 && RunBlend<1)
                BodyPose.BlendWith(Sample(Clips->Run,I),float(RunBlend));
            Joint.BlendWith(BodyPose,float(StrideBlend));
        }
        if (Strike>=0)
        {
            const double T = FMath::Min(Strike*24.,double(Clips->Swing.Num()-1));
            const int32 J = int32(T);
            FTransform Attack;
            Attack.Blend(Clips->Swing[J][I],Clips->Swing[FMath::Min(J+1,Clips->Swing.Num()-1)][I],float(T-J));
            Joint.BlendWith(Attack,float(Factory::Smooth(T,0,4)*(1.-Factory::Smooth(T,Clips->Contact+1,Clips->Swing.Num()-1))));
        }
        const FTransform Transform = Joint*Root;
        Part->SetWorldLocationAndRotation(Transform.GetLocation(),Transform.GetRotation());
    }
    UpdateOptics(Pitch,Scan);
}

void FOpeningSentinel::Sound(FName Key, float Volume, float Pitch)
{
    if (auto* Audio = G->Sounds.FindRef(Key))
    {
        const double Distance = FVector::Dist(Feet,G->Eye);
        const float Gain = Volume*float(1.-Factory::Smooth(Distance,250.,2600.));
        if (Gain>.01f)
            UGameplayStatics::PlaySoundAtLocation(G->World,Audio,Feet+FVector(0,0,60),Gain,Pitch,0.f,Directional.Get());
    }
}

bool FOpeningSentinel::Sees(bool bLit) const
{
    const FVector Eyes = Feet+FVector(0,0,SentinelEyeHeight);
    const FVector To = G->Eye-Eyes;
    const bool Alert = State!=EState::Patrol;
    const bool Low = G->CurrentGait()==Factory::EGait::Crawl || G->CurrentGait()==Factory::EGait::Sneak;
    const double Range = (bLit ? 2450. : 850.)*(Low ? .72 : 1.)*(Alert ? 1.24 : 1.);
    if (To.SizeSquared()>Range*Range) return false;
    const FVector Facing = FRotator(0,Yaw,0).Vector();
    if (To.SizeSquared2D()>105.*105. && (Facing|To.GetSafeNormal2D()) < (Alert ? .38 : .64)) return false;
    // Keep the transfer hunter and steps within melee height unchanged.
    // The high bay patrol looks up about 9 degrees, or 12 during pursuit.
    const FVector Body = G->Pawn->GetActorLocation();
    const bool Above = !bFast && Body.Z-G->Pawn->GetSimpleCollisionHalfHeight()>Feet.Z+SentinelMeleeHeight;
    const double Rise = IsChasing() ? .21 : .16;
    const FCollisionQueryParams Q(NAME_None,false,G->Pawn);
    auto Visible = [&](const FVector& Sample)
    {
        // Test each ray separately. A concealed torso cannot make an
        // exposed head above the cone visible over a shelf.
        if (Above && Sample.Z-Eyes.Z>Rise*FVector::Dist2D(Eyes,Sample)) return false;
        return !G->World->LineTraceTestByChannel(Eyes,Sample,ECC_Visibility,Q);
    };
    return Visible(G->Eye) || Visible(Body);
}

void FOpeningSentinel::Track(FVector Point, bool bChase)
{
    const EState Next = bChase ? EState::Chase : EState::Investigate;
    if (State!=Next)
    {
        Repath = Stalled = 0;
        // The scripted first activation is already scored by the scenario.
        // A fresh visual acquisition is a distinct event, once per pursuit.
        if (bChase && bSeeing && G->Sounds.Contains("Lock"))
            Sound("Lock",.67f);
        else if (bChase && !IsWaking() && (bSeeing || !G->Sounds.Contains("Wake")))
            Sound("Latch",.5f,.77f);
    }
    if (bSeeing) bConfirmed = true;
    State = Next;
    Last = Point;
    Memory = bChase ? (bFast ? 5. : 3.5) : 6.;
}

void FOpeningSentinel::HearImpact(FVector Point)
{
    if (!G || G->bPeaceful || State==EState::Idle || IsWaking() || bSeeing || Strike>=0) return;
    if (FVector::DistSquared(Feet,Point)>1800.*1800.) return;
    Point.Z = Feet.Z;
    Track(Point,false);
}

void FOpeningSentinel::Resume()
{
    // Peaceful mode can interrupt the cold sweep before it turns red.
    // Reinitialise the patrol beam even though its glass is also blue.
    if (IsWaking() && Beam.IsValid()) Beam->SetVisibility(false);
    State = EState::Patrol;
    bConfirmed = false;
    Memory = Stalled = Repath = 0;
    Path.Reset();
    double Best = MAX_dbl;
    bool HasClear=false;
    for (int32 I=0; I<Patrol.Num(); ++I)
    {
        const double Dist = FVector::DistSquared(Feet,Patrol[I]);
        // A shelf can separate the closest waypoint from a search position.
        const bool Reachable=bFast || Clear(Feet,Patrol[I]);
        if ((Reachable && !HasClear) || (Reachable==HasClear && Dist<Best))
        {
            Index=I;
            Best=Dist;
            HasClear=Reachable;
        }
    }
}

bool FOpeningSentinel::Clear(FVector From, FVector To) const
{
    // Raised capsule allows ordinary steps, but never a conveyor or a rack.
    const FVector Offset(0,0,105);
    return !G->World->SweepTestByChannel(From+Offset,To+Offset,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(35.f,74.f),FCollisionQueryParams(NAME_None,false,G->Pawn));
}

bool FOpeningSentinel::Ground(FVector& Next) const
{
    FHitResult Hit;
    const FVector At(Next.X,Next.Y,Feet.Z);
    if (!G->World->LineTraceSingleByChannel(Hit,At+FVector(0,0,36),At-FVector(0,0,48),
                                         ECC_Pawn,FCollisionQueryParams(NAME_None,false,G->Pawn)) ||
        Hit.ImpactNormal.Z < .68)
        return false;
    Next.Z = Hit.ImpactPoint.Z;
    return true;
}

void FOpeningSentinel::Plan(FVector Destination)
{
    Goal = Destination;
    Repath = State==EState::Chase ? .34 : .75;
    Path.Reset();
    bDirect = FMath::Abs(Feet.Z-Goal.Z)<38 && Clear(Feet,Goal);
    if (bDirect)
    {
        Path.Add(Goal);
        return;
    }
    // Same projection limits as Workshop's Type A. Use baked navigation where
    // present, but don't depend on a bake for moving shutters or runtime scenery.
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(G->World);
    FNavLocation Start, End;
    const FVector Extent(95,95,160);
    if (Nav && Nav->ProjectPointToNavigation(Feet,Start,Extent) &&
        Nav->ProjectPointToNavigation(Goal,End,Extent))
    {
        const auto* Result = UNavigationSystemV1::FindPathToLocationSynchronously(G->World,Start.Location,End.Location);
        if (Result && Result->IsValid() && !Result->IsPartial() && !Result->PathPoints.IsEmpty())
        {
            Path = Result->PathPoints;
            return;
        }
    }

    // Bounded visibility search. Map waypoints and the corners of live blocking
    // primitives are candidates, never destinations known from an unseen player.
    struct FNode
    {
        FVector Point;
        int32 Parent;
        double Cost;
        bool bDone = false;
    };
    TArray<FNode> Nodes;
    Nodes.Reserve(80);
    Nodes.Add(FNode{Feet,INDEX_NONE,0.});
    int32 Budget = 80;
    int32 Best = 0;
    for (int32 Pass=0; Pass<16 && Budget>0; ++Pass)
    {
        double Score = MAX_dbl;
        int32 Pick = INDEX_NONE;
        for (int32 I=0; I<Nodes.Num(); ++I)
        {
            if (Nodes[I].bDone) continue;
            const double F = Nodes[I].Cost+FVector::Dist(Nodes[I].Point,Goal);
            if (F<Score) { Score=F; Pick=I; }
        }
        if (Pick==INDEX_NONE) break;
        Nodes[Pick].bDone = true;
        const FVector At = Nodes[Pick].Point;
        const double Cost = Nodes[Pick].Cost;
        if (FVector::DistSquared(At,Goal)<FVector::DistSquared(Nodes[Best].Point,Goal))
            Best=Pick;
        const FVector Offset(0,0,105);
        FHitResult Hit;
        --Budget;
        const bool Blocked = G->World->SweepSingleByChannel(Hit,At+Offset,Goal+Offset,FQuat::Identity,
            ECC_Pawn,FCollisionShape::MakeCapsule(35.f,74.f),FCollisionQueryParams(NAME_None,false,G->Pawn));
        if (!Blocked && FMath::Abs(At.Z-Goal.Z)<38)
        {
            Best=Pick;
            Path.Add(Goal);
            break;
        }
        auto Offer = [&](FVector P)
        {
            const double Gap = FVector::Dist(At,P);
            if (Budget<=0 || Gap<30 || FMath::Abs(P.Z-At.Z)>Gap*.62) return;
            for (const FNode& N : Nodes)
                if (FVector::DistSquared(N.Point,P)<22.*22.) return;
            --Budget;
            if (Clear(At,P)) Nodes.Add(FNode{P,Pick,Cost+Gap});
        };
        if (Blocked && Hit.GetComponent())
        {
            FBox Box = Hit.GetComponent()->Bounds.GetBox();
            // A whole warehouse may share one instanced rack component.
            if (const auto* Batch = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent()))
            {
                FTransform Instance;
                if (Hit.Item!=INDEX_NONE && Batch->GetStaticMesh() &&
                    Batch->GetInstanceTransform(Hit.Item,Instance,true))
                    Box = Batch->GetStaticMesh()->GetBoundingBox().TransformBy(Instance);
            }
            Box = Box.ExpandBy(48.);
            for (double X : {Box.Min.X,Box.Max.X})
                for (double Y : {Box.Min.Y,Box.Max.Y})
                    Offer(FVector(X,Y,At.Z));
        }
        // Check the route first from the current position, then follow its
        // authored neighbours. This keeps cost bounded even for long routes.
        if (Pick==0)
        {
            const int32 Count = FMath::Min(Patrol.Num(),24);
            for (int32 I=0; I<Count; ++I) Offer(Patrol[(Index+I)%Patrol.Num()]);
        }
        else
        {
            const int32 Near = Patrol.IndexOfByPredicate([&](FVector P) {return P.Equals(At,1.);});
            if (Near>0) Offer(Patrol[Near-1]);
            if (Near>=0 && Near+1<Patrol.Num()) Offer(Patrol[Near+1]);
        }
    }
    for (int32 I=Best; I>0; I=Nodes[I].Parent)
        Path.Insert(Nodes[I].Point,0);
}

double FOpeningSentinel::Move(FVector Destination, double Dt, double Speed)
{
    Repath -= Dt;
    if (Repath<=0 || FVector::DistSquared(Goal,Destination)>230.*230.)
        Plan(Destination);
    else if (bDirect && bSeeing && !Path.IsEmpty())
        Path[0] = Destination;
    while (!Path.IsEmpty() && FVector::Dist2D(Feet,Path[0])<12)
        Path.RemoveAt(0);
    FVector Next = Path.IsEmpty() ? Destination : Path[0];
    const FVector Delta = Next-Feet;
    const double Error = FMath::FindDeltaAngleDegrees(Yaw,Delta.Rotation().Yaw);
    const double Rate = State==EState::Chase ? 355. : 155.;
    Yaw = FRotator::NormalizeAxis(Yaw+FMath::Clamp(Error,-Rate*Dt,Rate*Dt));
    if (FMath::Abs(Error)>56) return 0;
    if (!Path.IsEmpty())
    {
        const double StopAt = bSeeing ? 83. : 0.;
        const double Step = FMath::Min3(Speed*Dt,Delta.Size2D(),FMath::Max(0.,FVector::Dist2D(Feet,Destination)-StopAt));
        if (Step<=.01) return 0;
        Next = Feet+Delta.GetSafeNormal2D()*Step;
        if (Ground(Next) && Clear(Feet,Next))
        {
            Feet = Next;
            Stalled = 0;
            return Step;
        }
    }
    Stalled += Dt;
    if (Stalled>1.8 && State==EState::Patrol && Patrol.Num()>1)
    {
        Direction = -Direction;
        if (!Patrol.IsValidIndex(Index+Direction)) Direction=-Direction;
        Index+=Direction;
        Path.Reset();
        Repath = Stalled = 0;
    }
    return 0;
}

bool FOpeningSentinel::Tick(double Dt, bool bLit, bool bHidden)
{
    if (!G || !Marker.IsValid() || State==EState::Idle || G->bOpen || Dt<=0) return false;
    Dt = FMath::Min(Dt,.1);
    const FVector PlayerFeet = G->Pawn->GetActorLocation()-FVector(0,0,G->Pawn->GetSimpleCollisionHalfHeight());
    const double Distance = FVector::Dist(Feet,PlayerFeet);
    const bool Detect = !bHidden && !G->bPeaceful && !G->HasDied();
    Cooldown = FMath::Max(0.,Cooldown-Dt);
    if (G->bPeaceful && State!=EState::Patrol) Resume();
    if (IsWaking())
    {
        // No sensing, movement, footfalls or damage during the warning.
        WakeTime += Dt;
        if (WakeTime>=2.35) Track(Last,true);
        Pose();
        return false;
    }
    if (!Detect)
    {
        bSeeing = false;
        Strike = -1;
        Sense = 0;
    }
    else if ((Sense-=Dt)<=0)
    {
        Sense = Distance<400 ? .045 : (Distance<2800 ? .105 : .29);
        bSeeing = Sees(bLit);
        const bool Heard = G->NoiseRadius>0 && Distance<=G->NoiseRadius*(State==EState::Patrol ? 1. : 1.25);
        // Footsteps overhead can prompt investigation, but cannot keep a
        // blind pursuit locked to someone running along the racks.
        const bool Overhead = !bFast && PlayerFeet.Z>Feet.Z+SentinelEyeHeight;
        if (bSeeing || (Heard && !(Overhead && IsChasing())))
            Track(PlayerFeet,bSeeing || State==EState::Chase);
    }

    const double BeforeYaw = Yaw;
    bool Hit = false;
    const bool Close = Distance<122 && FMath::Abs(Feet.Z-PlayerFeet.Z)<SentinelMeleeHeight;
    if (Strike<0 && bSeeing && Close && Cooldown<=0 && Sees(bLit))
    {
        Strike = 0;
        Cooldown = 1.4;
        Yaw = (PlayerFeet-Feet).Rotation().Yaw;
        if (G->Sounds.Contains("StrikeDrive")) Sound("StrikeDrive",.60f);
        else Sound("Latch",.5f,1.22f);
    }

    double Moved = 0;
    if (Strike>=0)
    {
        const double Previous = Strike;
        Strike += Dt;
        const double Contact = Clips->Contact/24.;
        if (Previous<Contact && Strike>=Contact)
        {
            // Re-test at contact, not at wind-up. Breaking sight, hiding or
            // stepping behind a shelf during the swing must cancel damage.
            Hit = Detect && Close && G->bLethal && Sees(bLit) &&
                  (FRotator(0,Yaw,0).Vector()|(PlayerFeet-Feet).GetSafeNormal2D())>.4;
            Sound("Hammer_1",Hit ? .77f : .26f,Hit ? .9f : 1.15f);
        }
        if (Strike>=Clips->Swing.Num()/24.) Strike=-1;
    }
    else if (State==EState::Patrol)
    {
        if (FVector::Dist(Feet,Patrol[Index])<30)
        {
            if (Patrol.Num()>1)
            {
                if (!Patrol.IsValidIndex(Index+Direction)) Direction=-Direction;
                Index+=Direction;
                Repath=0;
            }
        }
        else Moved = Move(Patrol[Index],Dt,86.);
    }
    else if (State==EState::Search)
    {
        Memory -= Dt;
        Yaw = SweepYaw+82.*FMath::Sin((3.8-Memory)*1.65);
        if (Memory<=0) Resume();
    }
    else
    {
        Memory -= Dt;
        if (!bSeeing && (Memory<=0 || FVector::Dist(Feet,Last)<48 || Stalled>2.2))
        {
            if (bConfirmed && G->Sounds.Contains("Search")) Sound("Search",.53f);
            bConfirmed = false;
            State=EState::Search;
            SweepYaw=Yaw;
            Memory=3.8;
            Path.Reset();
        }
        else
            Moved = Move(Last,Dt,State==EState::Chase ? (bFast ? 402. : 340.) : 154.);
    }

    const double PreviousBlend = StrideBlend;
    const double OldPhase = Phase;
    RunBlend = FMath::Clamp(RunBlend+(State==EState::Chase ? 7. : -7.)*Dt,0.,1.);
    StrideBlend = FMath::Clamp(StrideBlend+(Moved>.01 ? 8. : -8.)*Dt,0.,1.);
    const bool Running = RunBlend>.5;
    const double NextPhase = Phase+Moved/(Running ? Clips->RunStride : Clips->WalkStride);
    // The retargeted run lands near frames 5 and 13 of 15.
    const double ContactOffset=Running ? .3 : .5;
    if (int32(OldPhase*2+ContactOffset)!=int32(NextPhase*2+ContactOffset))
    {
        const bool Servo=G->Sounds.Contains("ServoStep");
        if (Servo) Sound("ServoStep",Running ? .46f : .32f,SoundIndex%2 ? 1.06f : .93f);
        Sound(Factory::Indexed(Running ? TEXT("Metall_Rennen_") : TEXT("Metall_Gehen_"),
                               (SoundIndex++%4)+1),(Running ? .77f : .49f)*(Servo ? .78f : 1.f));
    }
    Phase = Factory::Wrap(NextPhase,1.);
    if (Moved>0 || Yaw!=BeforeYaw)
        Marker->SetActorLocationAndRotation(Feet,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    RenderIn -= Dt;
    if (Strike>=0 || RenderIn<=0 || (PreviousBlend>0 && StrideBlend==0))
    {
        Pose();
        RenderIn = Distance<1400 ? .025 : (Distance<3200 ? .05 : .16);
    }
    return Hit;
}
