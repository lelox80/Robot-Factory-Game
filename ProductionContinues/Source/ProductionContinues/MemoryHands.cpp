#include "MemoryBench.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// Override only the worker's arm chains after the ordinary movement pose.
// All targets are in the same world space as the latch and card, including
// the small camera lean. WorkerRig supplies a fresh base pose every frame.
bool FMemoryBench::Grip(int Side,FTransform Contact,double Weight,double Pinch)
{
    if (Weight<=0) return false;
    auto* Body=G->Pawn->FindComponentByClass<UPoseableMeshComponent>();
    if (!Body || !Body->IsVisible()) return false;
    const auto* Skin=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
    if (!Skin) return false;
    const auto& Ref=Skin->GetRefSkeleton();
    auto& Local=Body->BoneSpaceTransforms;
    const auto& Rest=Ref.GetRefBonePose();
    if (Local.Num()!=Rest.Num()) return false;
    auto Bone=[&](const TCHAR* Name){
        return Ref.FindBoneIndex(FName(*(FString(Name)+(Side>0?TEXT("_r"):TEXT("_l")))));
    };
    const int Upper=Bone(TEXT("upperarm")), Lower=Bone(TEXT("lowerarm")), Hand=Bone(TEXT("hand"));
    const int Index=Bone(TEXT("index_01")), Middle=Bone(TEXT("middle_01")), Pinky=Bone(TEXT("pinky_01"));
    if (Upper<0 || Lower<0 || Hand<0 || Index<0 || Middle<0 || Pinky<0) return false;
    auto Chain=[&](int Id,bool Base=true){
        auto T=FTransform::Identity;
        for (;Id>=0;Id=Ref.GetParentIndex(Id)) T*=Base?Rest[Id]:Local[Id];
        return Base?T:T*Body->GetComponentTransform();
    };
    auto Set=[&](int Id,const FTransform& Target,const FTransform& Parent){
        Local[Id].BlendWith(Target.GetRelativeTransform(Parent),Weight);
    };
    auto Point=[&](int Id,int Child,FVector From,FVector To){
        const auto Joint=Chain(Id);
        const auto Swing=FQuat::FindBetweenNormals((Chain(Child).GetLocation()-Joint.GetLocation()).GetSafeNormal(),
            (To-From).GetSafeNormal());
        return FTransform(Swing*Joint.GetRotation(),From);
    };

    // Place the index finger above the orange tab, thumb underneath.
    const auto WristRest=Chain(Hand);
    const FVector Origin=WristRest.GetLocation(), First=Chain(Index).GetLocation();
    const auto Basis=FRotationMatrix::MakeFromXY(Chain(Middle).GetLocation()-Origin,
        (Chain(Pinky).GetLocation()-First)*Side).ToQuat();
    const FQuat Palm=Contact.GetRotation()*FRotator(-8,-90-19.*Side,7.*Side).Quaternion();
    const FQuat Swing=Palm*Basis.Inverse();
    const FVector Root=Contact.TransformPosition({1.7*Side,5.7,3.+1.2*(1.-Pinch)});
    const FVector Wrist=Root-Swing.RotateVector(First-Origin);
    const FTransform HandWorld(Swing*WristRest.GetRotation(),Wrist);

    // In first person the normal torso is pulled back out of the near plane.
    // Bring the shoulder forward by just enough to keep both arm lengths.
    FVector Shoulder=G->Camera->GetComponentLocation()+Lean+
        G->Player->GetControlRotation().RotateVector({-11,19.*Side,-27});
    const double A=FVector::Dist(Chain(Upper).GetLocation(),Chain(Lower).GetLocation());
    const double B=FVector::Dist(Chain(Lower).GetLocation(),Origin);
    const auto Direction=(Wrist-Shoulder).GetSafeNormal();
    const double Reach=FMath::Clamp(FVector::Dist(Shoulder,Wrist),FMath::Abs(A-B)+.01,A+B-.1);
    Shoulder=Wrist-Direction*Reach;
    const double Along=(A*A-B*B+Reach*Reach)/(2.*Reach);
    const auto Bend=FVector::VectorPlaneProject(Contact.TransformVectorNoScale({.87*Side,.5,-1}),Direction).GetSafeNormal();
    const auto Elbow=Shoulder+Direction*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
    const auto U=Point(Upper,Lower,Shoulder,Elbow);
    const auto L=Point(Lower,Hand,Elbow,Wrist);
    Set(Upper,U,Chain(Ref.GetParentIndex(Upper),false));
    Set(Lower,L,U);
    Set(Hand,HandWorld,L);

    // Flex the actual phalanges. Leave twist bones, torso and gait to WorkerRig.
    const TCHAR* Fingers[]={TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky"),TEXT("thumb")};
    for (int I=0;I<5;++I)
    {
        const auto Phalanx=[&](int Number){ return Bone(*FString::Printf(TEXT("%s_0%d"),Fingers[I],Number)); };
        const int J0=Phalanx(1), J1=Phalanx(2), J2=Phalanx(3);
        if (J0<0 || J1<0 || J2<0) continue;
        // Some skeletons include a metacarpal between the wrist and the knuckle.
        const int Parent=Ref.GetParentIndex(J0);
        const auto ParentWorld=Chain(Parent).GetRelativeTransform(WristRest)*HandWorld;
        const FVector Knuckle=(Rest[J0]*ParentWorld).GetLocation();
        const bool Thumb=I==4;
        const FVector Tip=Contact.TransformPosition(Thumb?FVector(0,0,-1.23-3*(1-Pinch)):
            FVector(Side*I*1.83,.5+I*.78,1.3+2*(1-Pinch)-FMath::Max(I-1,0)*Pinch*1.6));
        const double FirstLength=FVector::Dist(Chain(J0).GetLocation(),Chain(J1).GetLocation());
        const double SecondLength=FVector::Dist(Chain(J1).GetLocation(),Chain(J2).GetLocation());
        const FVector Curl=Contact.TransformVectorNoScale(Thumb?FVector(-Side*1.6,0,-2.4):FVector(0,-.7,1.4));
        const FVector Between=Knuckle+((Tip-Knuckle)*.61+Curl).GetSafeNormal()*FirstLength;
        const FVector End=Between+(Tip-Between).GetSafeNormal()*SecondLength;
        const auto Finger=Point(J0,J1,Knuckle,Between);
        const auto Joint=Point(J1,J2,Between,End);
        Set(J0,Finger,ParentWorld);
        Set(J1,Joint,Finger);
        Local[J2].BlendWith(Rest[J2],Weight);
    }
    Body->MarkRefreshTransformDirty();
    return true;
}

void FMemoryBench::Pose(bool Visible)
{
    using Factory::Smooth;
    const bool Pull=Stage==EStage::Pulling, Load=Stage==EStage::Loading;
    const bool Empty=Stage!=EStage::Installed && !Pull;
    const bool Holding=Stage==EStage::Held;
    const double T=Phase;
    const double Reach=Busy()?Smooth(T,0,.54)*(1-Smooth(T,1.22,1.8)):0.;
    const double Release=Pull?Smooth(T,.34,.61):double(Empty);
    const FVector Catch=Head+FVector(-3.3*Release,0,0);
    Latch.Move(Catch,{});
    HandBound=false;
    Lean=FVector::ZeroVector;
    if (!Busy() && !Holding)
    {
        Card=FTransform(Stage==EStage::Installed?Head:Slot()-FVector(0,2.4,0));
        Cartridge.Move(Card.GetLocation(),{});
        Cartridge.Show(true);
        return;
    }
    Cartridge.Show(Visible);
    if (!Visible) return;
    const FVector Eye=G->Camera->GetComponentLocation();
    FRotator View=G->View;
    if (Busy())
    {
        const FVector Target=Pull?Head:Slot();
        Lean=(Target+FVector(0,45,17)-Eye)*Reach;
        const FRotator Focus=(Target+FVector(0,0,-2)-Eye-Lean).Rotation();
        View=FQuat::Slerp(InitialLook.Quaternion(),Focus.Quaternion(),Reach).Rotator();
        G->Player->SetControlRotation(View);
        G->Camera->AddAdditiveOffset(FTransform(FQuat::Identity,View.UnrotateVector(Lean)),-10.f*Reach);
    }
    const double Step=FMath::Min(1.,G->Pawn->GetVelocity().Size2D()/300.)*FMath::Sin(G->Time*10.);
    const FVector Carry=Eye+Lean+View.RotateVector({37,15.+.72*Step,-11.+Step});
    const FQuat Tilt=View.Quaternion()*FRotator(5,90,25).Quaternion();
    const double Free=Pull?Smooth(T,.92,1.52):Load?1.-Smooth(T,.04,.81):1.;
    const FVector Track=Pull?Head+FVector(0,12.*Smooth(T,.69,1.02),0):
        Slot()+FVector(0,11.-13.4*Smooth(T,.83,1.16),0);
    Card=FTransform(FQuat::Slerp(FQuat::Identity,Tilt,Free),
        FMath::Lerp(Track,Carry,Free)+FVector(0,0,3.8*FMath::Sin(Free*UE_DOUBLE_PI)));
    Cartridge.Move(Card.GetLocation(),Card.Rotator());
    const double Right=Pull?Smooth(T,.14,.59):Load?1.-Smooth(T,1.18,1.67):1.;
    const double Pinch=Pull?Smooth(T,.51,.69):Load?1.-Smooth(T,1.12,1.30):1.;
    const FTransform Contact(Card.GetRotation(),Card.TransformPosition({2.1,4.52,0}));
    HandBound=Grip(1,Contact,Right,Pinch);
    if (Pull) Grip(-1,FTransform(Catch+FVector(-6,2.,0)),Smooth(T,.02,.38)*(1.-Smooth(T,.89,1.31)),Release);
    else if (Load) Grip(-1,FTransform(Slot()+FVector(-11,1,-1)),Reach,.25);
}
