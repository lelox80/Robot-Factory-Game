#include "OpeningHands.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"

namespace OpeningGrip
{
// Rest is the worker's bind pose in the working frame, including the clavicles.
// Preserve both segment lengths even during the last few frames of follow-through.
bool Arm(const FReferenceSkeleton& Ref, const TArray<FTransform>& Rest, TArray<FTransform>& Local,
         int Side, FVector Wrist, FVector Across, FVector Face, bool Rail,
         double Grip, double Lift, double Weight)
{
    auto Joint=[&](const TCHAR* Name){
        return Ref.FindBoneIndex(FName(*(FString(Name)+(Side<0?TEXT("_l"):TEXT("_r")))));
    };
    const int A=Joint(TEXT("upperarm")), B=Joint(TEXT("lowerarm")), C=Joint(TEXT("hand"));
    const FVector Shoulder=Rest[A].GetLocation();
    const auto Offset=[&](int From,int To){ return Rest[To].GetLocation()-Rest[From].GetLocation(); };
    const double Upper=Offset(A,B).Size(), Lower=Offset(B,C).Size();
    const FVector Ray=(Wrist-Shoulder).GetSafeNormal();
    const double Range=FVector::Dist(Wrist,Shoulder);
    const double Length=FMath::Clamp(Range,FMath::Abs(Upper-Lower)+.1,Upper+Lower-.05);
    const double Along=(Upper*Upper-Lower*Lower+Length*Length)/(2.*Length);
    const FVector Pole=FVector::VectorPlaneProject(Across*(Side*.77)-FVector::UpVector-Face*.26,Ray).GetSafeNormal();
    const FVector Elbow=Shoulder+Ray*Along+Pole*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
    Wrist=Shoulder+Ray*Length;
    auto Aim=[&](int Bone,int Child,FVector From,FVector To){
        const auto Swing=FQuat::FindBetweenNormals(Offset(Bone,Child).GetSafeNormal(),(To-From).GetSafeNormal());
        return FTransform(Swing*Rest[Bone].GetRotation(),From);
    };
    const FTransform ArmPose=Aim(A,B,Shoulder,Elbow);
    const FTransform Sleeve=Aim(B,C,Elbow,Wrist);
    Local[A].BlendWith(ArmPose.GetRelativeTransform(Rest[Ref.GetParentIndex(A)]),Weight);
    Local[B].BlendWith(Sleeve.GetRelativeTransform(ArmPose),Weight);

    // Mirror about the middle metacarpal. The thumb stays on the near face
    // while the fingertips come over the lip and close against its upper face.
    const FVector Fingers=Offset(C,Joint(TEXT("middle_01")));
    const FVector Width=Offset(Joint(TEXT("index_01")),Joint(TEXT("pinky_01")))*Side;
    const auto Bind=FRotationMatrix::MakeFromXY(Fingers,Width).ToQuat();
    const auto Edge=FRotationMatrix::MakeFromXY(Face,Across).ToQuat();
    const auto Palm=Edge*FRotator(50.-22.*Lift,Side*10.*Lift,Side*19.*Lift).Quaternion();
    const FTransform Glove(Palm*Bind.Inverse()*Rest[C].GetRotation(),Wrist);
    Local[C].BlendWith(Glove.GetRelativeTransform(Sleeve),Weight);

    // The unposed glove already has some curl. Straighten it while reaching.
    const auto& BindLocal=Ref.GetRefBonePose();
    auto Flex=[&](const TCHAR* Name,double Open,double Closed){
        const int I=Joint(Name);
        if (I==INDEX_NONE) return;
        const FVector Axis=Rest[I].GetRotation().UnrotateVector(Bind.GetAxisY());
        FTransform Phalanx=BindLocal[I];
        Phalanx.ConcatenateRotation(FQuat(Axis,FMath::DegreesToRadians(FMath::Lerp(Open,Closed,Grip))));
        Local[I].BlendWith(Phalanx,Weight);
    };
    Flex(TEXT("thumb_01"),-29.,-46.);
    Flex(TEXT("thumb_02"),0.,8.);
    Flex(TEXT("thumb_03"),0.,0.);
    Flex(TEXT("index_01"),-16.,11.);
    Flex(TEXT("middle_01"),-18.,9.);
    Flex(TEXT("ring_01"),-13.,11.);
    Flex(TEXT("pinky_01"),-12.,3.);
    // The longer fingers can hook the far edge of the 78 mm rail.
    Flex(TEXT("index_02"),-9.,Rail?22.:19.);
    Flex(TEXT("middle_02"),-9.,Rail?22.:19.);
    Flex(TEXT("ring_02"),-9.,19.);
    Flex(TEXT("pinky_02"),-9.,19.);
    Flex(TEXT("index_03"),-4.,Rail?26.:7.);
    Flex(TEXT("middle_03"),-4.,Rail?26.:7.);
    Flex(TEXT("ring_03"),-4.,7.);
    Flex(TEXT("pinky_03"),-4.,7.);
    return FMath::Abs(Range-Length)<.01 && Grip>.99 && Weight>.99;
}
}

void FOpeningHands::Stop()
{
    if (Bounce.IsValid()) Bounce->SetVisibility(false);
    Object=NAME_None;
    Reach=0.;
    Contact=Moving=false;
}

// Menus and checkpoint jumps may skip the worker update. Restore the last
// unmodified pose here only. During play the worker already wrote a fresh one.
void FOpeningHands::Reset()
{
    if (!Active()) return;
    if (Body.IsValid() && Body->BoneSpaceTransforms.Num()==Before.Num())
    {
        Body->BoneSpaceTransforms=Before;
        Body->MarkRefreshTransformDirty();
    }
    if (Camera.IsValid())
    {
        Camera->ClearAdditiveOffset();
        Camera->AddAdditiveOffset(PreviousOffset,PreviousFov);
    }
    Stop();
}

void FOpeningHands::Update(FFactoryGame& Game, double Dt, FName HeldTask, double Charge,
                           bool Unbraced, double Unpin, bool Pushed, double Push, bool Enabled)
{
    using Factory::Smooth;
    if (!Enabled || Game.Field.Busy() || Game.Movement->IsFalling() ||
        (!HeldTask.IsNone() && HeldTask!="Brace" && HeldTask!="Obstruction"))
    {
        Stop();
        return;
    }
    if (!Active())
    {
        if (HeldTask.IsNone() || Charge<=0.) return;
        Body=Game.Pawn->FindComponentByClass<UPoseableMeshComponent>();
        if (!Body.IsValid() || !Body->GetSkinnedAsset()) return;
        Camera=Game.Camera;
        Object=HeldTask;
        Start=Game.Part(Object)->GetActorLocation();
    }
    const bool Cart=Object=="Obstruction";
    const bool Committed=Cart?Pushed:Unbraced;
    const double Travel=Committed?(Cart?Push:Unpin):0.;
    const bool Holding=HeldTask==Object && Game.Held.Contains(EKeys::E);
    Reach=Committed?1.:Holding?Charge:FMath::Max(0.,Reach-3.*Dt);
    if (!Body.IsValid() || !Camera.IsValid() || Reach<=0. || Travel>=.59)
    {
        Stop();
        return;
    }

    // Follow the moving front rim, not the cart pivot. The cart's nearer
    // diagonal strip is pitched, so each wrist lands at a different height.
    const auto* Fixture=Game.Part(Cart?FName("Barricade3"):Object);
    const FTransform& Frame=Fixture->GetActorTransform();
    const FVector Face=-Frame.GetUnitAxis(EAxis::Y);
    const FVector Across=Frame.GetUnitAxis(EAxis::X);
    const FVector Up=Frame.GetUnitAxis(EAxis::Z);
    const FVector Sideways=FVector::UpVector^Face;
    const FVector Rim=Frame.TransformPosition(Cart?FVector(0,50,50):FVector(0,50,116));
    const FVector Shift=Game.Part(Object)->GetActorLocation()-Start;
    const FVector Stroke=Shift.GetClampedToMaxSize(39.);
    const FVector Edge=Rim+(Cart?38.:-20.)*Across-Shift+Stroke;
    const double Weight=Smooth(Reach,0.,.50)*(1.-Smooth(Travel,.34,.59));
    const double Load=Smooth(Reach,.68,.99)*(1.-Smooth(Travel,.03,.24));
    const FVector Center=Edge-.43*Stroke;
    const FVector Anchor=Center-Face*(49.-4.*Load)+FVector::UpVector*(Cart?-23.:15.);
    const FQuat Facing=FRotator(0.,Face.Rotation().Yaw-90.,0.).Quaternion();
    const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
    auto& Local=Body->BoneSpaceTransforms;
    Before=Local;
    Rest=Ref.GetRefBonePose();
    const FTransform Stance(Facing,Anchor-FVector::UpVector*143.6);
    for (int I=0;I<Rest.Num();++I)
    {
        Rest[I]*=I?Rest[Ref.GetParentIndex(I)]:Stance;
        // Pin the torso to its bind pose, keeping the worker's hidden head.
        if (I && Ref.GetBoneName(I)!="neck_01")
            Local[I].BlendWith(Ref.GetRefBonePose()[I],Weight);
    }
    Local[0].BlendWith(Rest[0].GetRelativeTransform(Body->GetComponentTransform()),Weight);
    Contact=true;
    for (int Side:{-1,1})
    {
        const double Delay=Side<0?.08:0.;
        const double Plant=Smooth(Reach,.16+Delay,.57+Delay);
        const double Off=Smooth(Travel,Side<0?.226:.189,Side<0?.43:.39);
        const double Lift=1.-Plant*(1.-Off);
        const double Grip=Smooth(Reach,.48+Delay,.68+Delay)*(1.-Smooth(Travel,Side<0?.216:.18,Side<0?.31:.28));
        const FVector Wrist=FMath::Lerp(Edge,Center,Lift)+Across*(Side*17.)-Face*(5.8+23.*Lift)-Up*4.27+
            Sideways*(Side*8.*Lift)+FVector::UpVector*(35.*Lift*(1.-Lift)-29.*Lift*Lift);
        const bool PlantedHand=OpeningGrip::Arm(Ref,Rest,Local,Side,Wrist,Across,Face,Cart,Grip,Lift,Weight);
        Contact=Contact && PlantedHand;
    }
    Moving=Shift.SizeSquared()>.01;
    Body->MarkRefreshTransformDirty();

    // Lean into the planted palms without changing the pawn, aim or collision.
    const FVector Focus=Center+.19*Stroke;
    const FVector Eye=Center-Face*(44.-4.*Load)+FVector::UpVector*((Cart?15.:36.)-3.*Load);
    // The main beam stays at the shoulder. Return just a little of its spill
    // onto the gloves during close contact, without lighting the fog or the yard.
    if (FApp::CanEverRender())
    {
        const auto* Beam=Game.Pawn->FindComponentByClass<USpotLightComponent>();
        if (Beam && Beam->IsVisible() && Weight>.01)
        {
            if (!Bounce.IsValid())
            {
                auto* Light=NewObject<UPointLightComponent>(Game.Pawn,NAME_None,RF_Transient);
                Light->SetMobility(EComponentMobility::Movable);
                Light->SetCastShadows(false);
                Light->SetVolumetricScatteringIntensity(0.f);
                Light->SetUseInverseSquaredFalloff(false);
                Light->SetLightFalloffExponent(2.f);
                Light->SetAttenuationRadius(96.f);
                Light->SetLightColor(FLinearColor(1.f,.873f,.704f));
                Light->RegisterComponent();
                Bounce=Light;
            }
            Bounce->SetWorldLocation(Eye+FVector::UpVector*9.);
            Bounce->SetIntensity(float(Weight*.85));
            Bounce->SetVisibility(true);
        }
        else if (Bounce.IsValid()) Bounce->SetVisibility(false);
    }
    const FQuat View=Game.Player->GetControlRotation().Quaternion();
    const FQuat Tilt=View.Inverse()*(Focus-Eye).Rotation().Quaternion();
    const FVector Offset=View.UnrotateVector(Eye-Game.Camera->GetComponentLocation());
    Camera->GetAdditiveOffset(PreviousOffset,PreviousFov);
    Camera->ClearAdditiveOffset();
    FTransform Framing=PreviousOffset;
    Framing.BlendWith(FTransform(Tilt,Offset),Weight);
    Camera->AddAdditiveOffset(Framing,PreviousFov);
}
