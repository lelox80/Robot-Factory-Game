#include "WorkerRig.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Animation/AnimInstance.h"

using namespace Factory;
namespace
{
const FTransform Facing(FRotator(0,-90,0));
TArray<FTransform> RestPose(USkeletalMesh *Mesh)
{
    const FReferenceSkeleton &Ref = Mesh->GetRefSkeleton();
    TArray<FTransform> Result = Ref.GetRefBonePose();
    for (int32 i=0; i<Result.Num(); ++i)
        Result[i] *= i ? Result[Ref.GetParentIndex(i)] : Facing;
    return Result;
}
}
void FWorkerRig::Setup(FFactoryGame &Game)
{
    G = &Game;
    auto *Mesh = G->Asset<USkeletalMesh>(TEXT("/Game/Kits/Worker/SK_Worker"));
    auto *Driver = G->Pawn->GetMesh();
    auto *Anim = LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Kits/Worker/ABP_Worker.ABP_Worker_C"));
    if (!Mesh || !Driver || !Driver->GetSkeletalMeshAsset() || !Anim) return;
    auto Target = RestPose(Mesh);
    auto Source = RestPose(Driver->GetSkeletalMeshAsset());
    const FReferenceSkeleton &Ref = Mesh->GetRefSkeleton();
    for (int32 i=0; i<Target.Num(); ++i)
    {
        const FName Name = Ref.GetBoneName(i);
        Id.Add(Name,i);
        int32 Index = Driver->GetBoneIndex(Name);
        FQuat Correction = Index < 0 ? FQuat::Identity : Source[Index].GetRotation().Inverse()*Target[i].GetRotation();
        Bones.Add({Ref.GetParentIndex(i),Index,Target[i],Correction});
    }
    for (auto Key : {"root","pelvis","head","neck_01","spine_05","spine_01"})
        if (!Id.Contains(Key)) return;
    for (auto Side : {TEXT("_l"),TEXT("_r")})
        for (auto Part : {TEXT("thigh"),TEXT("calf"),TEXT("foot"),TEXT("upperarm"),TEXT("lowerarm"),
                          TEXT("hand"),TEXT("middle_01"),TEXT("index_01"),TEXT("pinky_01")})
            if (!Id.Contains(FName(*(FString(Part)+Side)))) return;
    for (auto Key : {"pelvis","spine_01","spine_02","spine_03","spine_04","spine_05","neck_01","neck_02","head",
         "upperarm_l","upperarm_r","lowerarm_l","lowerarm_r","hand_l","hand_r","thigh_l","thigh_r","calf_l","calf_r","foot_l","foot_r"})
        if (Id.Contains(Key)) Solved.Add(Id[Key]);
    Driver->SetAnimInstanceClass(Anim);
    TInlineComponentArray<USkeletalMeshComponent*> Meshes(G->Pawn);
    for (auto *Component : Meshes)
    {
        Component->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Component->SetHiddenInGame(true, false);
        Component->SetCastShadow(false);
    }
    auto *Visual = NewObject<UPoseableMeshComponent>(G->Pawn);
    Visual->SetupAttachment(G->Pawn->GetRootComponent());
    Visual->SetSkinnedAssetAndUpdate(Mesh);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visual->SetCanEverAffectNavigation(false);
    Visual->SetBoundsScale(2.4f);
    Visual->RegisterComponent();
    Body = Visual;
    Pose = Target;
    Base = Target;
    Observer = G->World->SpawnActor<ACameraActor>();
    Observer->GetCameraComponent()->bConstrainAspectRatio = false;
    Observer->GetCameraComponent()->SetFieldOfView(68);
    UE_LOG(LogTemp,Display,TEXT("Worker bound %d joints, arm %s, foot %s"),Bones.Num(),
        *Target[Id["upperarm_l"]].GetLocation().ToString(),*Target[Id["foot_l"]].GetLocation().ToString());
}
void FWorkerRig::Toggle()
{
    if (!Observer.IsValid()) return;
    Third = !Third;
    if (!Third) Preview = 0;
    Orbit = -80;
    Elevation = 0;
    G->Player->SetViewTarget(Third ? static_cast<AActor*>(Observer.Get()) : G->Pawn);
}
FString FWorkerRig::PreviewName() const
{
    const TCHAR *Names[] = {TEXT("Off"),TEXT("Sneak"),TEXT("Crawl")};
    return Names[Preview];
}
void FWorkerRig::NextPreview()
{
    if (!Third) Toggle();
    if (Third) Preview = (Preview+1)%3;
}

void FWorkerRig::Aim(int32 Start, int32 Child, FVector Origin, FVector End)
{
    FVector Original = Bones[Child].Rest.GetLocation()-Bones[Start].Rest.GetLocation();
    const FQuat Swing = FQuat::FindBetweenNormals(Original.GetSafeNormal(),(End-Origin).GetSafeNormal());
    Pose[Start] = FTransform(Swing*Bones[Start].Rest.GetRotation(),Origin);
}
void FWorkerRig::Chain(int32 A, int32 B, int32 C, FVector Target, FVector Bend)
{
    double Upper = FVector::Dist(Bones[B].Rest.GetLocation(),Bones[A].Rest.GetLocation());
    double Lower = FVector::Dist(Bones[C].Rest.GetLocation(),Bones[B].Rest.GetLocation());
    FVector Root = Pose[A].GetLocation();
    FVector Ray = (Target-Root).GetSafeNormal();
    double Reach = FMath::Clamp(FVector::Dist(Target,Root),FMath::Abs(Upper-Lower)+.1,Upper+Lower-.05);
    double Along = (Upper*Upper-Lower*Lower+Reach*Reach)/(2*Reach);
    FVector Pole = FVector::VectorPlaneProject(Bend,Ray).GetSafeNormal();
    FVector Joint = Root+Ray*Along+Pole*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
    Target = Root+Ray*Reach;
    Aim(A,B,Root,Joint);
    Aim(B,C,Joint,Target);
    Pose[C].SetLocation(Target);
}
void FWorkerRig::LowPose(double Crawl, double Amplitude)
{
    const double Wave = cos(Phase)*Amplitude;
    const double Rise = sin(Phase)*sin(Phase)*Amplitude;
    const auto Mix = [Crawl](double A,double B){return FMath::Lerp(A,B,Crawl);};
    const int32 Hip = Id["pelvis"], Neck = Id["neck_01"];
    const FVector Origin = Bones[Hip].Rest.GetLocation();
    const FVector Center(Mix(-15,-48),Mix(2.6,3.8)*Wave,Mix(58-2*Rise,27+1.6*Rise));
    const FQuat Back = FRotator(Mix(-38,-86),Wave*Mix(4,7),-2*Wave).Quaternion();
    const FQuat Head = FRotator(-10-9*Crawl,2*Wave,0).Quaternion();
    const FVector NeckPoint = Center+Back.RotateVector(Bones[Neck].Rest.GetLocation()-Origin);
    for (int32 i=0;i<Bones.Num();++i)
    {
        const auto &Rest = Bones[i].Rest;
        if (!i) {Pose[i]=Rest;continue;}
        Pose[i] = FTransform(Back*Rest.GetRotation(),Center+Back.RotateVector(Rest.GetLocation()-Origin));
    }
    for (auto N : {"neck_01","neck_02","head"})
    {
        int32 i=Id[N];
        auto &Rest = Bones[i].Rest;
        Pose[i] = FTransform(Head*Rest.GetRotation(),NeckPoint+Head.RotateVector(Rest.GetLocation()-Bones[Neck].Rest.GetLocation()));
    }
    for (int Side : {-1,1})
    {
        auto Joint = [&](const TCHAR *Name){return Id.FindChecked(FName(*(FString(Name)+(Side<0?TEXT("_l"):TEXT("_r")))));};
        int A=Joint(TEXT("thigh")),B=Joint(TEXT("calf")),C=Joint(TEXT("foot"));
        // Linear travel while planted, eased reversal during the return stroke.
        const double Swing = sin(Phase)*Side;
        const double Contact = 1.-2.*FMath::Acos(FMath::Clamp(cos(Phase)*Side,-1.,1.))/UE_DOUBLE_PI;
        const double Step = (Swing >= 0 ? Contact : cos(Phase)*Side)*Amplitude;
        const double Up = FMath::Max(0.,-Swing)*Amplitude;
        Pose[A].SetLocation(Center + FVector(0,Side*10,-2.5));
        FVector Ankle(Mix(0,-118),Side*Mix(14,17),Mix(8.35,15)+Up*Mix(8,5));
        Ankle += Travel*Mix(29.5,11)*Step;
        Chain(A,B,C,Ankle,FVector(1-1.6*Crawl,Side*Mix(.17,1.35),-Crawl));
        Pose[C].SetRotation(FRotator(Mix(-8*Up,-125),Side*10,0).Quaternion()*Bones[C].Rest.GetRotation());

        A=Joint(TEXT("upperarm")); B=Joint(TEXT("lowerarm")); C=Joint(TEXT("hand"));
        const double Lift = FMath::Max(0.,Swing)*Amplitude;
        FVector Wrist(Mix(34,Third?39:54),Side*Mix(27,18),Mix(65+Step*5,5+Lift*(Third?10:14)));
        const double Reach = Swing < 0 ? Contact*Amplitude : Wave*Side;
        Wrist -= Travel*Mix(13,Third?19:12)*Reach;
        Chain(A,B,C,Wrist,FVector(-1,Side*Mix(.46,1),Mix(-.2,-1.45)));
        FVector Fingers = Bones[Joint(TEXT("middle_01"))].Rest.GetLocation()-Bones[C].Rest.GetLocation();
        FVector Across = Bones[Joint(TEXT("pinky_01"))].Rest.GetLocation()-Bones[Joint(TEXT("index_01"))].Rest.GetLocation();
        FQuat From = FRotationMatrix::MakeFromXY(Fingers,Across*Side).ToQuat();
        FQuat To = FRotator(Mix(-26,5-9*Lift),-Side*Mix(19,9),Side*Mix(62,3)).Quaternion();
        Pose[C].SetRotation(To*From.Inverse()*Bones[C].Rest.GetRotation());
    }
}
void FWorkerRig::Camera(double Height,double Crawl,double Crouch,double Landing,double Bob)
{
    auto *Cam = G->Camera;
    Cam->ClearAdditiveOffset();
    double Side = Crouch * Effort * (1+1.6*Crawl) * cos(Phase);
    double Dip = Landing > 0 ? 4.5*sin(UE_DOUBLE_PI*Landing/.24) : 0.;
    double Bounce = Effort*Crouch*(.6+.6*Crawl)*sin(2*Phase);
    // Let the eye follow the supporting shoulder just before the hips cross the rail.
    const double Vault = Traverse.Kind==ETraverse::Vault ?
        Smooth(Traverse.Phase,.04,.33)*(1.-Smooth(Traverse.Phase,.43,.78)) : 0.;
    const FRotator Tilt(-Dip*.32-14*Vault,0,9*Vault-Side*.48);
    FVector Offset=FVector(-11*Vault,Side,Bounce-Dip-26*Vault)*Bob;
    if (!Third && Traverse.Kind==ETraverse::PullUp)
    {
        // Frame the lip consistently even when the feet can still touch the ground.
        const double T=Traverse.Phase;
        const double Rise=Smooth(T,.27,.68);
        const double Lock=Smooth(T,0,.18)*(1-Smooth(T,.52,.84));
        const FVector Framed=Traverse.Edge-Traverse.Forward*(48-14*Rise)
            + FVector(0,0,-6+76*Rise+5*Smooth(T,.08,.17)*(1-Smooth(T,.17,.27)));
        Offset+=G->Player->GetControlRotation().UnrotateVector(Framed-Cam->GetComponentLocation())*Lock*Traverse.Weight();
        if (Traverse.Hanging() && G->Meter.IsValid() && G->SprintCapacity>0)
        {
            const double Reserve=G->Meter->GetFloatingPointPropertyValue(G->Meter->ContainerPtrToValuePtr<void>(G->Pawn));
            const double Strain=1-Smooth(Reserve/G->SprintCapacity,0,.25);
            Offset+=FVector(0,.41*sin(G->Time*26),.45*cos(G->Time*32)-3)*Strain*Bob;
        }
    }
    else if (!Third && Traverse.Kind==ETraverse::StepUp)
    {
        const double T=Traverse.Phase;
        const double Lock=Smooth(T,0,.2)*(1-Smooth(T,.32,.65));
        const FVector Framed=Traverse.Edge-Traverse.Forward*52+FVector(0,0,49+23*Smooth(T,.15,.55));
        Offset+=G->Player->GetControlRotation().UnrotateVector(Framed-Cam->GetComponentLocation())*Lock;
    }
    Cam->AddAdditiveOffset(FTransform((Tilt*Bob).Quaternion(),Offset),0);
    const bool Free = Third && !G->bOpen && G->Player->IsInputKeyDown(EKeys::LeftAlt);
    if (Free != bOrbiting)
    {
        G->Player->SetIgnoreLookInput(Free);
        bOrbiting = Free;
    }
    if (!Third || !Observer.IsValid()) return;
    if (!G->bOpen)
    {
        float X,Y;
        G->Player->GetInputMouseDelta(X,Y);
        if (G->Player->IsInputKeyDown(EKeys::LeftAlt))
        {
            Orbit += X*.42;
            Elevation = FMath::Clamp(Elevation+Y*.35,-55.,55.);
        }
    }
    FRotator Angle(-9 + Elevation,G->Pawn->GetActorRotation().Yaw+Orbit,0);
    FVector Center = G->Pawn->GetActorLocation() + FVector(0,0,90-30*Crouch-30*Crawl-Height);
    FVector End = Center - Angle.Vector()*295;
    FHitResult Hit;
    if (G->World->SweepSingleByChannel(Hit,Center,End,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(10),FCollisionQueryParams(NAME_None,false,G->Pawn)))
        End = Hit.Location;
    Observer->SetActorLocationAndRotation(End,Angle);
}

void FWorkerRig::Update(double Dt,bool Concealed,double Landing,double Bob)
{
    if (!Body.IsValid()) return;
    if (Concealed && Third) Toggle();
    if (!Third && bOrbiting) { G->Player->SetIgnoreLookInput(false); bOrbiting=false; }
    Body->SetVisibility(!Concealed);
    if (Concealed) {G->Camera->ClearAdditiveOffset();return;}
    auto *Driver=G->Pawn->GetMesh();
    auto &Anim=Driver->GetComponentSpaceTransforms();
    const double Height = G->Pawn->GetSimpleCollisionHalfHeight();
    FVector Local = G->Pawn->GetActorQuat().UnrotateVector(G->Pawn->GetVelocity());
    Local.Z=0;
    double Speed = Local.Size();
    if (Speed > 2 || G->Movement->IsFalling() || Traverse.Active()) Preview=0;
    const double Low = Preview ? 1 : Smooth(G->CameraDrop(),0,59);
    const double Crawl = Preview ? double(Preview==2) : Smooth(G->CameraDrop(),59,124);
    if (Preview) { Speed = Crawl ? (G->Scenario=="Workshop" ? 80 : 50) : 115; Local = FVector(Speed,0,0); }
    Effort = FMath::FInterpConstantTo(Effort,Speed>2 ? 1. : 0.,Dt,8.);
    if (Speed>2) Travel = FMath::VInterpTo(Travel,Local/Speed,Dt,13.);
    Phase = Wrap(Phase+Dt*Speed*UE_DOUBLE_PI/FMath::Lerp(118.,76.,Crawl),2*UE_DOUBLE_PI);
    // Keep full hand travel at the new cadence but damp the faster shoulder motion at the eye.
    if (Crawl>0 && G->Scenario=="Workshop")
        Bob *= 1.-Crawl*.45*Smooth(Speed,80,140);
    Camera(Height,Crawl,Low,Landing,Bob);
    const FVector Eye = G->Pawn->GetActorTransform().InverseTransformPosition(G->Camera->GetComponentLocation());
    const double Clearance = FMath::Lerp(FMath::Lerp(26.,52.,Low),12.,Crawl);
    // Hide the head only inside the operator's eyes. A robot can look back at the operator.
    const AActor* ViewTarget=G->Player->GetViewTarget();
    const bool External=Third || (ViewTarget && ViewTarget->ActorHasTag("RobotSensor"));
    double Shift = External ? 0 : Eye.X - Clearance;
    double Blend = Low;
    if (Traverse.Active())
    {
        Blend = Traverse.Weight();
        if (!External) Shift -= 23*Blend;
        TraversePose(Shift);
    }
    Body->SetRelativeLocationAndRotation(FVector(Shift,0,-Height+1.8),FRotator(0,-90,0));
    if (Low > 0 && !Traverse.Active()) LowPose(Crawl,Effort);
    auto &LocalBones = Body->BoneSpaceTransforms;
    for (int32 i=0;i<Bones.Num();++i)
    {
        auto &Bone=Bones[i];
        if (Anim.IsValidIndex(Bone.Source))
        {
            Base[i]=Anim[Bone.Source]*Facing;
            Base[i].SetRotation(Base[i].GetRotation()*Bone.Correction);
        }
        else Base[i] = Bone.Rest;
        const int Parent = Bone.Parent;
        FTransform Normal = Base[i].GetRelativeTransform(Parent>=0?Base[Parent]:Facing);
        if (Blend>0 && Parent>=0)
        {
            FTransform Relative = Pose[i].GetRelativeTransform(Pose[Parent]);
            // Fingers, twist bones and toes follow their animated parents.
            if (!Solved.Contains(i))
                Relative=Bone.Rest.GetRelativeTransform(Bones[Parent].Rest);
            Normal.BlendWith(Relative,Blend);
        }
        if (!External && i==Id["neck_01"]) Normal.SetScale3D(FVector::ZeroVector);
        LocalBones[i]=Normal;
    }
    Body->MarkRefreshTransformDirty();
}
