#include "DoorHands.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// WorkerRig has already written a fresh pose, including the gait and hidden head.
// Override only the active arms. The collider scale is for the unit cube, while
// the hardware and all contact offsets below are authored in centimetres.
void FDoorHands::Animate(FFactoryGame& G, const FTransform& Leaf, const FTransform& Cart,
                         double Grip, double Roll, double Side, double Handle, double Travel)
{
    using Factory::Smooth;
    Contacts=0;
    if (Roll<=0 && Grip<=0) return;
    auto* Body=G.Pawn->FindComponentByClass<UPoseableMeshComponent>();
    if (!Body || !Body->IsVisible()) return;
    const auto* Skin=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
    if (!Skin) return;
    const auto& Ref=Skin->GetRefSkeleton();
    const auto& Bind=Ref.GetRefBonePose();
    auto& Local=Body->BoneSpaceTransforms;
    if (Local.Num()!=Bind.Num()) return;
    TArray<FTransform,TInlineAllocator<96>> Rest;
    Rest.Append(Bind);
    for (int I=1; I<Rest.Num(); ++I) Rest[I]*=Rest[Ref.GetParentIndex(I)];

    FTransform Offset;
    float Fov;
    G.Camera->GetAdditiveOffset(Offset,Fov);
    const FVector Eye=G.Camera->GetComponentLocation()+G.Player->GetControlRotation().RotateVector(Offset.GetLocation());
    const bool Both=Roll>0;
    const FQuat Facing=(Both?Cart:Leaf).GetRotation()*FRotator(0,Both?-90.:-90.*Side,0).Quaternion();
    const FVector Ahead=Facing.GetAxisX(), Right=Facing.GetAxisY(), Up=Facing.GetAxisZ();
    const FQuat Lever=FRotator(25.*Handle,0,0).Quaternion();
    const FQuat Contact=Both?Facing:Leaf.GetRotation()*Lever*FRotator(0,-90.*Side,0).Quaternion();
    // Alternate the load between shoulders as each foot plants. Drive it from
    // distance, so pausing or reversing the cart cannot slide either hand.
    const double Step=Both?FMath::Sin(Travel*UE_DOUBLE_PI*4.):0.;
    const double Load=Both?FMath::Sin(Travel*UE_DOUBLE_PI):0.;

    for (double H : {-1.,1.})
    {
        if (!Both && H!=Side) continue;
        auto Bone=[&](const TCHAR* Name){
            return Ref.FindBoneIndex(FName(*(FString(Name)+(H>0?TEXT("_r"):TEXT("_l")))));
        };
        const int Upper=Bone(TEXT("upperarm")), Lower=Bone(TEXT("lowerarm")), Hand=Bone(TEXT("hand"));
        const int First=Bone(TEXT("index_01")), Middle=Bone(TEXT("middle_01")), Last=Bone(TEXT("pinky_01"));
        if (Upper<0 || Lower<0 || Hand<0 || First<0 || Middle<0 || Last<0) continue;
        const double Reach=Both?Roll:Grip;
        const double Delay=Both && H<0?.075:0.;
        const double Weight=Smooth(Reach,Delay,.42+Delay);
        if (Weight<=0) continue;
        const double Plant=Smooth(Reach,.14+Delay,.86+Delay);
        const double Curl=Smooth(Reach,.66+Delay,.98);
        const FVector Center=Both?Cart.TransformPositionNoScale({H*25.,39,48}):
            Leaf.TransformPositionNoScale(FVector(47,13.*Side,1)+Lever.RotateVector({-11,0,0}));

        // The middle knuckle lands just beyond the crown of the grip. Clear
        // the square lever's far corner before wrapping the fingertips under it.
        auto Span=[&](int A,int B){ return Rest[B].GetLocation()-Rest[A].GetLocation(); };
        const FQuat PalmRest=FRotationMatrix::MakeFromXY(Span(Hand,Middle),Span(First,Last)*H).ToQuat();
        const FQuat Palm=Contact*FRotator(-3.-10.*Curl,-8.*H*(1.-Plant),23.*H*(1.-Plant)).Quaternion();
        const FQuat Turn=Palm*PalmRest.Inverse();
        const FVector Knuckle=Center+Contact.RotateVector({Both?2.:2.3,-.62*H,Both?3.98:4.1});
        const FVector Ready=Eye+Ahead*17.+Right*(H*25.)-Up*37.;
        const FVector Wrist=FMath::Lerp(Ready,Knuckle-Turn.RotateVector(Span(Hand,Middle)),Plant)
            +Up*(28.*Plant*(1.-Plant)+6.*Plant*(1.-Curl));

        // Keep both bone lengths. The first-person torso is deliberately set
        // back behind the eye, so only the shoulder follows the lean.
        FVector Shoulder=Eye+Ahead*(-6.+Load*(2.+H*Step))+Right*(19.*H+2.*Step*Load)
            -Up*(25.+Load*(2.+Step*Step));
        const double A=Span(Upper,Lower).Size(), B=Span(Lower,Hand).Size();
        const FVector Ray=(Wrist-Shoulder).GetSafeNormal();
        const double Length=FMath::Clamp(FVector::Dist(Wrist,Shoulder),FMath::Abs(A-B)+.1,A+B-.1);
        Shoulder=Wrist-Ray*Length;
        const double Along=(A*A-B*B+Length*Length)/(2.*Length);
        const FVector Bend=FVector::VectorPlaneProject(Right*(H*.72)-Up-Ahead*.2,Ray).GetSafeNormal();
        const FVector Elbow=Shoulder+Ray*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        // Use the elbow plane for the sleeve and the palm for forearm twist.
        // This keeps the roll continuous as the door sweeps through a right angle.
        auto Frame=[](FVector X,FVector Y){ return FRotationMatrix::MakeFromXY(X,Y).ToQuat(); };
        const FTransform Arm(Frame(Elbow-Shoulder,Wrist-Elbow)*
            Frame(Span(Upper,Lower),Span(Lower,Hand)).Inverse()*Rest[Upper].GetRotation(),Shoulder);
        const FTransform Sleeve(Frame(Wrist-Elbow,Palm.GetAxisY())*
            Frame(Span(Lower,Hand),PalmRest.GetAxisY()).Inverse()*Rest[Lower].GetRotation(),Elbow);
        const FTransform Glove(Turn*Rest[Hand].GetRotation(),Wrist);
        FTransform Parent=FTransform::Identity;
        for (int I=Ref.GetParentIndex(Upper); I>=0; I=Ref.GetParentIndex(I)) Parent*=Local[I];
        Parent*=Body->GetComponentTransform();
        Local[Upper].BlendWith(Arm.GetRelativeTransform(Parent),Weight);
        Local[Lower].BlendWith(Sleeve.GetRelativeTransform(Arm),Weight);
        Local[Hand].BlendWith(Glove.GetRelativeTransform(Sleeve),Weight);

        // SK_Worker's bind pose already curls the shorter fingers. Angles are
        // incremental at the three joints, mirrored about the palm's width.
        auto Finger=[&](const TCHAR* Name,FVector Open,FVector Closed){
            const FVector Angles=FMath::Lerp(Open,Closed,Curl);
            for (int J=0; J<3; ++J)
            {
                const int I=Bone(*FString::Printf(TEXT("%s_0%d"),Name,J+1));
                if (I<0) continue;
                const int Base=Ref.GetParentIndex(I);
                if (!J && Base!=Hand) Local[Base].BlendWith(Bind[Base],Weight);
                FTransform Pose=Bind[I];
                const FVector Axis=Rest[I].GetRotation().UnrotateVector(PalmRest.GetAxisY());
                Pose.SetRotation(Pose.GetRotation()*FQuat(Axis,FMath::DegreesToRadians(Angles[J])));
                Local[I].BlendWith(Pose,Weight);
            }
        };
        Finger(TEXT("index"), {-23,-11,-5},{19,34,32});
        Finger(TEXT("middle"),{-25,-12,-6},{23,19,44});
        Finger(TEXT("ring"),  {-18,-10,-4},{20,27,42});
        Finger(TEXT("pinky"), {-14,-10,-4},{-9,24,34});
        Finger(TEXT("thumb"), {  6,  0, 0},{34,-19,-39});
        ++Contacts;
    }
    if (Contacts) Body->MarkRefreshTransformDirty();
}
