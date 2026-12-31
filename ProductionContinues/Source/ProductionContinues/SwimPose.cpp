#include "SwimPose.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

namespace
{
// Right wrist in centimetres from the eyes, then palm pitch, yaw and roll.
// The long glide gives the kick time to finish before the next catch.
struct FStrokeKey
{
    FVector Wrist, Palm;
};
const FStrokeKey Breast[] = {
    {{46,11,-20},{  1, -6, 12}}, {{45,15,-21},{ -7,  2,  0}},
    {{39,31,-24},{-22,  6,-27}}, {{23,42,-32},{-38,-15,-45}},
    {{14,29,-38},{-20,-49, -4}}, {{19,13,-32},{ 10,-28, 54}},
    {{37,10,-23},{ 10, -5, 65}}, {{45,10,-20},{  5, -3, 32}}
};
const FStrokeKey FrontCrawl[] = {
    {{46,16,-19},{ -8, -8, 24}}, {{44,18,-24},{-26, -8,  1}},
    {{32,22,-42},{-55,-16,  0}}, {{ 7,22,-58},{-78,-26,  2}},
    {{-22,33,-47},{-89,-33, 17}},{{-13,46,-22},{-55,-16, 47}},
    {{20,44,-10},{-28,-19, 62}}, {{39,27,-12},{-16,-12, 49}}
};

FStrokeKey Stroke(const FStrokeKey (&Keys)[8], double Phase)
{
    const double T = Phase*8.;
    const int I = FMath::FloorToInt(T);
    auto Sample = [&](FVector FStrokeKey::*Field)
    {
        const FVector A = Keys[(I+7)%8].*Field, B = Keys[I].*Field;
        const FVector C = Keys[(I+1)%8].*Field, D = Keys[(I+2)%8].*Field;
        return FMath::CubicInterp(B,(C-A)*.5,C,(D-B)*.5,T-I);
    };
    return {Sample(&FStrokeKey::Wrist),Sample(&FStrokeKey::Palm)};
}
}

void FSwimPose::Animate(FFactoryGame& Game, double Dt, bool Active, bool Under, double Speed, bool Fast)
{
    using Factory::Smooth;
    if ((!Active && Weight<=0.) || !Game.Pawn) return;
    const FVector Position = Game.Pawn->GetActorLocation();
    if (Weight<=0.)
    {
        LastPosition = Position;
        Phase = Drive = Crawl = Rise = 0.;
        Depth = Under ? 1. : 0.;
    }
    Weight = FMath::FInterpConstantTo(Weight,Active?1.:0.,Dt,Active?3.8:5.5);
    if (Weight<=0.) return;
    if (Active)
    {
        const double Vertical = (Position.Z-LastPosition.Z)/FMath::Max(1.,Dt*Speed);
        Rise = FMath::FInterpTo(Rise,FMath::Clamp(Vertical,-1.,1.)*Smooth(Speed,20.,90.),Dt,6.);
        Drive = FMath::FInterpTo(Drive,Smooth(Speed,5.,165.),Dt,7.);
        Crawl = FMath::FInterpTo(Crawl,Fast?1.:0.,Dt,6.);
        Depth = FMath::FInterpTo(Depth,Under?1.:0.,Dt,6.);
    }
    LastPosition = Position;
    Phase = Factory::Wrap(Phase+Dt*(.47+Drive*(.23+.32*Crawl)),1.);
    const double Cycle = 2.*UE_DOUBLE_PI*Phase;
    const double Roll = Drive*Crawl*FMath::Cos(Cycle);
    const double Heave = FMath::Sin(Cycle);

    auto* Body = Game.Pawn->FindComponentByClass<UPoseableMeshComponent>();
    if (!Body || !Body->IsVisible()) return;
    const auto* Skin = Cast<USkeletalMesh>(Body->GetSkinnedAsset());
    if (!Skin) return;
    const auto& Ref = Skin->GetRefSkeleton();
    const auto& Bind = Ref.GetRefBonePose();
    auto& Local = Body->BoneSpaceTransforms;
    const int Hip = Ref.FindBoneIndex(TEXT("pelvis")), Neck = Ref.FindBoneIndex(TEXT("neck_01"));
    const int Left = Ref.FindBoneIndex(TEXT("upperarm_l")), Right = Ref.FindBoneIndex(TEXT("upperarm_r"));
    if (Local.Num()!=Bind.Num() || Hip<0 || Neck<0 || Left<0 || Right<0) return;
    TArray<FTransform,TInlineAllocator<96>> Rest, Pose;
    Rest.Append(Bind);
    Pose.Append(Bind);
    for (int I=1; I<Rest.Num(); ++I) Rest[I]*=Rest[Ref.GetParentIndex(I)];
    auto Span = [&](int A,int B){ return Rest[B].GetLocation()-Rest[A].GetLocation(); };
    auto Frame = [](FVector X,FVector Y){ return FRotationMatrix::MakeFromXY(X,Y).ToQuat(); };

    // Pivot the whole worker around the shoulder line. The bent neck keeps
    // the external view upright. WorkerRig owns first-person head visibility.
    const FRotator Look = Game.Player->GetControlRotation().GetNormalized();
    const FQuat Gaze = FRotator(FMath::Clamp(Look.Pitch,-65.,60.),Look.Yaw,0.).Quaternion();
    const FQuat Flat = FRotator(0,Look.Yaw,0).Quaternion();
    const FVector Eye = Game.Camera->GetComponentLocation();
    const double Lean = -17.-Drive*(53.+9.*Depth)+Rise*(17.+16.*Depth);
    const FQuat Back = Flat*FRotator(Lean,5.*Roll,-12.*Roll).Quaternion();
    const FQuat Facing = FRotator(0,-90,0).Quaternion();
    const FRotator Nape(.68*FMath::Clamp(Look.Pitch,-65.,0.),Look.Yaw,0);
    const FVector Center = Eye+Nape.RotateVector({-10.,1.4*Roll,-25.+1.4*Heave-2.*Depth});
    const FVector Shoulders = (Rest[Left].GetLocation()+Rest[Right].GetLocation())*.5;
    const FTransform Torso(Back*Facing,Center-(Back*Facing).RotateVector(Shoulders));
    Pose[Hip] = (Rest[Hip]*Torso).GetRelativeTransform(Bind[0]*Body->GetComponentTransform());
    const FQuat Head = Flat*FRotator(Lean*.35+Look.Pitch*.35,0,0).Quaternion()*Facing;
    const int Spine = Ref.GetParentIndex(Neck);
    Pose[Neck].SetRotation((Rest[Spine]*Torso).GetRotation().Inverse()*Head*Rest[Neck].GetRotation());
    Pose[Neck].SetScale3D(Local[Neck].GetScale3D());

    const FStrokeKey Slow = Stroke(Breast,Phase);
    for (double H : {-1.,1.})
    {
        auto Bone = [&](const TCHAR* Name){
            return Ref.FindBoneIndex(FName(*(FString(Name)+(H>0?TEXT("_r"):TEXT("_l")))));
        };
        const int Upper=H<0?Left:Right, Lower=Bone(TEXT("lowerarm")), Hand=Bone(TEXT("hand"));
        const int Thigh=Bone(TEXT("thigh")), Shin=Bone(TEXT("calf")), Boot=Bone(TEXT("foot"));
        const int First=Bone(TEXT("index_01")), Middle=Bone(TEXT("middle_01")), Last=Bone(TEXT("pinky_01"));
        if (Lower<0 || Hand<0 || Thigh<0 || Shin<0 || Boot<0 || First<0 || Middle<0 || Last<0) return;
        const int Collar=Ref.GetParentIndex(Upper);
        const double T = Factory::Wrap(Phase+(H<0?.5:0.),1.);
        const double Recovery = Smooth(T,.48,.67)*(1.-Smooth(T,.78,.99));
        FStrokeKey FastKey = Stroke(FrontCrawl,T);
        FastKey.Wrist.Z -= Depth*Recovery*14.;
        const FVector Float(34.+4.*Heave,24.+9.*FMath::Cos(Cycle),-23.-2.*Heave);
        const FVector Drift(-6.+6.*Heave,-24.-7.*Heave,24.*Heave);
        FVector Reach = FMath::Lerp(Float,FMath::Lerp(Slow.Wrist,FastKey.Wrist,Crawl),Drive);
        FVector Angles = FMath::Lerp(Drift,FMath::Lerp(Slow.Palm,FastKey.Palm,Crawl),Drive);
        Reach.Y *= H;
        Reach.Z += 5.*Rise;
        const FQuat Palm = Gaze*FRotator(Angles.X+10.*Rise,H*Angles.Y,H*Angles.Z).Quaternion();
        FVector Wrist = Eye+Gaze.RotateVector(Reach);
        // Fold back from a bulkhead before the glove passes through it.
        const FVector Tip = Wrist+Palm.GetAxisX()*19.;
        FHitResult Hit;
        if (Game.World->SweepSingleByChannel(Hit,Center,Tip,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(6.f),FCollisionQueryParams(NAME_None,false,Game.Pawn)))
        {
            const FVector Slide = Flat.RotateVector({0.,H*.42,-.25});
            const double Push = FMath::Max(0.,(Hit.Location-Tip)|Hit.Normal);
            Wrist += (Hit.Normal+FVector::VectorPlaneProject(Slide,Hit.Normal))*Push;
        }

        // Lead the catch with the collarbone. All joints retain their bind
        // offsets, including when a wall stops the hand or the view turns.
        const FTransform Base = Rest[Collar]*Torso;
        const double Lift = Smooth(Reach.X,0.,45.);
        const FVector Out = Base.TransformVectorNoScale(Bind[Upper].GetLocation()).GetSafeNormal();
        const FQuat Lead = FQuat::FindBetweenNormals(Out,(Out+Gaze.GetAxisX()*(.13+.28*Lift)).GetSafeNormal());
        const FTransform Clavicle(Lead*Base.GetRotation(),Base.GetLocation());
        Pose[Collar] = Clavicle.GetRelativeTransform(Rest[Ref.GetParentIndex(Collar)]*Torso);
        const FVector Shoulder = (Bind[Upper]*Clavicle).GetLocation();
        const double A = Span(Upper,Lower).Size(), B = Span(Lower,Hand).Size();
        const FVector Ray = (Wrist-Shoulder).GetSafeNormal();
        const double Length = FMath::Clamp(FVector::Dist(Wrist,Shoulder),13.,A+B-.25);
        Wrist = Shoulder+Ray*Length;
        const double Along = (A*A-B*B+Length*Length)/(2.*Length);
        // Carry the elbow plane around the stroke. Projecting a fixed pole
        // onto the arm would flip it when looking down during recovery.
        const FVector Pole = Gaze.RotateVector({0.,H,-.72+1.86*Drive*Crawl*Recovery});
        const FVector Bend = FQuat::FindBetweenNormals(Gaze.GetAxisX(),Ray).RotateVector(Pole.GetSafeNormal());
        const FVector Elbow = Shoulder+Ray*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        const FQuat PalmRest = Frame(Span(Hand,Middle),H*Span(First,Last));
        const FQuat ArmTurn = Frame(Elbow-Shoulder,Wrist-Elbow)*Frame(Span(Upper,Lower),Span(Lower,Hand)).Inverse();
        const FQuat Cuff = FQuat::FindBetweenNormals(Palm.GetAxisX(),(Wrist-Elbow).GetSafeNormal())*Palm;
        const FQuat CuffTurn = Cuff*Frame(Span(Lower,Hand),PalmRest.GetAxisY()).Inverse();
        const FQuat Arm = ArmTurn*Rest[Upper].GetRotation();
        const FQuat Sleeve = CuffTurn*Rest[Lower].GetRotation();
        const FQuat Fingers = FQuat::Slerp(Cuff,Palm,FMath::Min(1.,.85/FMath::Max(.01,Cuff.AngularDistance(Palm))));
        const FQuat Glove = Fingers*PalmRest.Inverse()*Rest[Hand].GetRotation();
        Pose[Upper].SetRotation(Clavicle.GetRotation().Inverse()*Arm);
        Pose[Lower].SetRotation(Arm.Inverse()*Sleeve);
        Pose[Hand].SetRotation(Sleeve.Inverse()*Glove);

        // Open the naturally curled gloves to catch water and relax them
        // slightly as the elbows come through on the return.
        const double Cup = FMath::Lerp(Smooth(Phase,.28,.50)*(1.-Smooth(Phase,.52,.79)),Recovery,Crawl);
        for (auto Digit : {TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
            for (int J=1; J<=3; ++J)
            {
                const int I = Bone(*FString::Printf(TEXT("%s_0%d"),Digit,J));
                if (I<0) continue;
                const FVector Axis = Rest[I].GetRotation().UnrotateVector(PalmRest.GetAxisY());
                const double Open = (J==1?-22.:J==2?-12.:-6.)*(1.-.45*Cup);
                Pose[I].SetRotation(Bind[I].GetRotation()*FQuat(Axis,FMath::DegreesToRadians(Open)));
            }

        // Draw the heels in as the arms recover, then snap the boots back.
        // The faster stroke uses a six-beat kick with the ankle trailing.
        const double Tuck = Smooth(Phase,.31,.66)*(1.-Smooth(Phase,.66,.89));
        const double Beat = H*FMath::Sin(3.*Cycle);
        const double BendHip = FMath::Lerp(21.+14.*H*Heave,FMath::Lerp(4.+38.*Tuck,7.+12.*Beat,Crawl),Drive);
        const double Knee = FMath::Lerp(45.+24.*H*Heave,FMath::Lerp(9.+85.*Tuck,16.+13.*H*FMath::Sin(3.*Cycle-.8),Crawl),Drive);
        const double Spread = FMath::Lerp(16.,4.+18.*Tuck*(1.-Crawl),Drive);
        const FQuat UpperLeg = Back*FRotator(BendHip,0,-H*Spread).Quaternion();
        const FQuat LowerLeg = UpperLeg*FRotator(-Knee,0,0).Quaternion();
        const FQuat Foot = LowerLeg*FRotator(-42.+30.*Tuck*(1.-Crawl),H*Spread,0).Quaternion();
        auto Turn = [&](int I,FQuat Rotation){ return Rotation*Facing*Rest[I].GetRotation(); };
        Pose[Thigh].SetRotation(Turn(Hip,Back).Inverse()*Turn(Thigh,UpperLeg));
        Pose[Shin].SetRotation(Turn(Thigh,UpperLeg).Inverse()*Turn(Shin,LowerLeg));
        Pose[Boot].SetRotation(Turn(Shin,LowerLeg).Inverse()*Turn(Boot,Foot));
    }
    for (int I=0; I<Local.Num(); ++I) Local[I].BlendWith(Pose[I],Smooth(Weight));
    Body->MarkRefreshTransformDirty();
}
