#include "WorkshopCupboard.h"
#include "FactoryGame.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// Run after WorkerRig each frame. Base follows the case, so both hands stay
// planted while the operator takes two short steps and settles against it.
int PoseWorkshopShoulder(FFactoryGame& Game, FVector Base, double Direction,
                         double Weight, double Load, double Travel)
{
    if (Weight<=0. || !Game.Pawn) return 0;
    auto* Body=Game.Pawn->FindComponentByClass<UPoseableMeshComponent>();
    if (!Body || !Body->IsVisible()) return 0;
    const auto* Skin=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
    if (!Skin) return 0;
    const auto& Ref=Skin->GetRefSkeleton();
    const auto& Bind=Ref.GetRefBonePose();
    auto& Local=Body->BoneSpaceTransforms;
    if (Local.Num()!=Bind.Num()) return 0;
    TArray<FTransform,TInlineAllocator<96>> Rest;
    Rest.Append(Bind);
    for (int I=1; I<Rest.Num(); ++I) Rest[I]*=Rest[Ref.GetParentIndex(I)];

    const double D=Direction<0. ? -1. : 1.;
    const double Step=FMath::Sin(2.*UE_DOUBLE_PI*Travel)*Load;
    const double Dip=Step*Step;
    auto Side=[D](double X,double Y,double Z){ return FVector(X*D,Y,Z); };
    auto Frame=[](FVector X,FVector Y){ return FRotationMatrix::MakeFromXY(X,Y).ToQuat(); };
    // Keep the sleeves with the approaching operator. Only register onto
    // the cabinet once the feet are alongside it, especially on reversal.
    FVector Offset=Game.Pawn->GetActorLocation()-Base-Side(-94,6,0);
    Offset.Z=0.;
    const double Approach=1.-Factory::Smooth(Offset.Size(),18.,60.);
    if (Approach<=0.) return 0;
    Offset.X=D*FMath::Min(0.,D*Offset.X);
    Base+=Offset*(1.-Factory::Smooth(Weight,.65,1.));
    int Contacts=0;
    for (bool Brace : {true,false})
    {
        // The near sleeve takes the weight. The opposite hand reaches across
        // the chest first and steadies the case higher up, fingers pointing up.
        const double H=Brace ? D : -D;
        const double Blend=Factory::Smooth(Weight,0.,.61)*Approach;
        const double Plant=Factory::Smooth(Weight,Brace?.33:.20,Brace?1.:.88);
        auto Bone=[&](const TCHAR* Name){
            return Ref.FindBoneIndex(FName(*(FString(Name)+(H>0?TEXT("_r"):TEXT("_l")))));
        };
        const int Upper=Bone(TEXT("upperarm")), Lower=Bone(TEXT("lowerarm")), Hand=Bone(TEXT("hand"));
        const int First=Bone(TEXT("index_01")), Middle=Bone(TEXT("middle_01")), Last=Bone(TEXT("pinky_01"));
        if (Upper<0 || Lower<0 || Hand<0 || First<0 || Middle<0 || Last<0) continue;
        auto Span=[&](int A,int B){ return Rest[B].GetLocation()-Rest[A].GetLocation(); };

        // Offsets are measured to the joint centres, including the jacket
        // and glove thickness outside the 49 cm half-width of the case.
        const FVector Ready=Brace ? Side(-68,0,92) : Side(-87,-19,101);
        const FVector Press=Brace ? Side(-53.95,-11,104) : Side(-53.4,-15,124);
        const FVector Wrist=Base+FMath::Lerp(Ready,Press,Plant);
        const double Seam=D>0. ? -57.44 : -57.8; // Slightly wider left sleeve.
        const FVector Shoulder=Base+Side(-10,4,5)*(1.-Plant)+(Brace
            ? Side(Seam-.3*(1.-Load),13.+Step,127.-2.*Load-Dip)
            : Side(-91.-Load+Step,-2.-Step,134.-Load-Dip));
        const FVector Pole=Brace ? Side(-.4,.4,-1) : Side(-.25,-.6,-1);
        const FVector Ray=(Wrist-Shoulder).GetSafeNormal();
        const double A=Span(Upper,Lower).Size(), B=Span(Lower,Hand).Size();
        const double Length=FMath::Clamp(FVector::Dist(Wrist,Shoulder),FMath::Abs(A-B)+.1,A+B-.1);
        const double Along=(A*A-B*B+Length*Length)/(2.*Length);
        const FVector Bend=FVector::VectorPlaneProject(Pole,Ray).GetSafeNormal();
        const FVector Elbow=Shoulder+Ray*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));

        const FVector Fingers=Brace ? FVector(0,-1,.37) : FVector(0,-.17,1);
        const FQuat Palm=Frame(Fingers,FVector::CrossProduct(Side(-1,0,0),Fingers));
        const FQuat PalmRest=Frame(Span(Hand,Middle),Span(First,Last)*H);
        const FTransform Arm(Frame(Elbow-Shoulder,Wrist-Elbow)*
            Frame(Span(Upper,Lower),Span(Lower,Hand)).Inverse()*Rest[Upper].GetRotation(),Shoulder);
        const FTransform Sleeve(Frame(Wrist-Elbow,Palm.GetAxisY())*
            Frame(Span(Lower,Hand),PalmRest.GetAxisY()).Inverse()*Rest[Lower].GetRotation(),Elbow);
        const FTransform Glove(Palm*PalmRest.Inverse()*Rest[Hand].GetRotation(),Wrist);
        FTransform Parent=FTransform::Identity;
        for (int I=Ref.GetParentIndex(Upper); I>=0; I=Ref.GetParentIndex(I)) Parent*=Local[I];
        Parent*=Body->GetComponentTransform();
        Local[Upper].BlendWith(Arm.GetRelativeTransform(Parent),Blend);
        Local[Lower].BlendWith(Sleeve.GetRelativeTransform(Arm),Blend);
        Local[Hand].BlendWith(Glove.GetRelativeTransform(Sleeve),Blend);

        // Flatten the glove's curled bind pose against the sheet metal.
        auto Open=[&](const TCHAR* Name,FVector Angles){
            for (int J=0; J<3; ++J)
            {
                const int I=Bone(*FString::Printf(TEXT("%s_0%d"),Name,J+1));
                if (I<0) continue;
                const int Metacarpal=Ref.GetParentIndex(I);
                if (!J && Metacarpal>=0 && Metacarpal!=Hand)
                    Local[Metacarpal].BlendWith(Bind[Metacarpal],Blend);
                FTransform Pose=Bind[I];
                const FVector Axis=Rest[I].GetRotation().UnrotateVector(PalmRest.GetAxisY());
                Pose.SetRotation(Pose.GetRotation()*FQuat(Axis,FMath::DegreesToRadians(Angles[J])));
                Local[I].BlendWith(Pose,Blend);
            }
        };
        for (const TCHAR* Finger : {TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
            Open(Finger,{-19,-10,-6});
        Open(TEXT("thumb"),{-33,-7,0});
        ++Contacts;
    }
    if (Contacts) Body->MarkRefreshTransformDirty();
    return Contacts;
}
