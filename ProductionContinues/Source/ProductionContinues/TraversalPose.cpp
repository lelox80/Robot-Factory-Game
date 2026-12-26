#include "WorkerRig.h"
#include "FactoryGame.h"

using namespace Factory;

void FWorkerRig::TraversePose(double Shift)
{
    const bool Vault = Traverse.Kind==ETraverse::Vault;
    const bool Pull = Traverse.Kind==ETraverse::PullUp;
    const double T = Traverse.Phase;
    const double Arch = FMath::Square(sin(UE_DOUBLE_PI*T));
    const double Brace = Smooth(T,Pull?.33:.05,Pull?.65:.33)*(1-Smooth(T,.69,.97));
    const double Fold = Vault ? Smooth(T,.12,.43)*(1-Smooth(T,.57,.88)) : Brace;
    FVector Edge = G->Pawn->GetActorTransform().InverseTransformPosition(Traverse.Edge);
    Edge += FVector(-Shift,0,G->Pawn->GetSimpleCollisionHalfHeight()-1.8);
    const FVector Origin = Bones[Id["pelvis"]].Rest.GetLocation();
    const FVector Hip(0,0,96-(Vault ? 0 : 11*Brace));
    const FQuat Lean=FRotator(Vault?-20*Arch:-12-29*Brace,Vault?14*Arch:-8*Brace,Vault?56*Arch:0).Quaternion();
    const FQuat Head=FRotator(Pull?14-35*Brace:-14,0,0).Quaternion();
    const FVector Neck = Bones[Id["neck_01"]].Rest.GetLocation();
    for (int32 i=0;i<Bones.Num();++i)
    {
        const auto &Rest=Bones[i].Rest;
        Pose[i]=i ? FTransform(Lean*Rest.GetRotation(),Hip+Lean.RotateVector(Rest.GetLocation()-Origin)) : Rest;
    }
    for (auto Key : {"neck_01","neck_02","head"})
    {
        const int i=Id[Key];
        const auto &Rest=Bones[i].Rest;
        Pose[i]=FTransform(Head*Rest.GetRotation(),Hip+Lean.RotateVector(Neck-Origin)+Head.RotateVector(Rest.GetLocation()-Neck));
    }
    for (int Side : {-1,1})
    {
        auto Joint=[&](const TCHAR *Name){return Id.FindChecked(FName(*(FString(Name)+(Side<0?TEXT("_l"):TEXT("_r")))));};
        int A=Joint(TEXT("thigh")),B=Joint(TEXT("calf")),C=Joint(TEXT("foot"));
        FVector Ankle;
        FVector Knee(1,Side*.45,0);
        if (Vault)
        {
            // The outside knee leads. Both boots clear the rail opposite the planted hand.
            double Swing=Smooth(T,.08,.72);
            Ankle=FVector(-33+Swing*67+Side*10,-62*Fold+Side*12,10+Fold*(79-Side*9));
            Knee=FVector(1,-.95*Fold,.75*Fold);
        }
        else
        {
            const bool Lead=Side<0;
            // In first person wait for the chest to clear the edge before planting
            // the lead boot. An early high knee otherwise passes through the left glove.
            const bool LowView=!Third && !Pull;
            const double Plant=LowView ? Smooth(T,Lead?.37:.56,Lead?.69:.91) :
                Smooth(T,Lead?(Pull?.46:.12):(Pull?.67:.46),Lead?(Pull?.70:.47):.90);
            const double Lift=sin(UE_DOUBLE_PI*Plant);
            double WallOffset=FMath::Min(Edge.X-29.,-6.);
            FVector Before(WallOffset,Side*13,10+((Lead?28:12)*Traverse.Weight()));
            FVector After(Edge.X+19+Side*6,Side*12,Edge.Z+9);
            Ankle=FMath::Lerp(Before,After,Smooth(Plant,.34,1));
            Ankle.Z=FMath::Lerp(Before.Z,After.Z,Smooth(Plant,0,.62))+Lift*18;
            if (LowView)
            {
                Ankle.X=FMath::Min(Ankle.X,24.);
                Ankle.Z=FMath::Min(Ankle.Z,61.);
            }
            Knee=FVector(.41,Side*(.87+Lift),.45*Lift+.8*Plant);
        }
        Chain(A,B,C,Ankle,Knee);
        Pose[C].SetRotation(FRotator(-16*Fold,Side*9,Vault?25*Arch:0).Quaternion()*Bones[C].Rest.GetRotation());

        A=Joint(TEXT("upperarm")); B=Joint(TEXT("lowerarm")); C=Joint(TEXT("hand"));
        const bool FreeHand=Vault && Side<0;
        FVector Wrist=Edge+FVector(Vault?-1:9,Side*(Vault?17:26),3);
        const double Release=Smooth(T,Vault?.59:Pull?.58:.36,Vault?.83:.79);
        const bool ViewGrip=!Vault && !Third;
        if (ViewGrip)
        {
            // The heel of the glove sits just outside the lip. Let each hand push off in turn.
            const double Lift=Pull ? Smooth(T,.27,.66) : Smooth(T,.1,.51);
            const double Off=Pull ? Smooth(T,Side<0?.54:.60,Side<0?.73:.79) :
                                    Smooth(T,Side<0?.34:.41,Side<0?.59:.65);
            const FVector Shoulder=Edge+(Pull ? FVector(-46-10*Lift,Side*(24+12*Lift),-35+Lift*52) :
                                                FVector(-54,Side*37,16+15*Lift));
            Pose[A].SetLocation(FMath::Lerp(Shoulder, Hip+FVector(-Shift-29,Side*30,37),Off));
            Wrist=FMath::Lerp(Edge+FVector(Pull?-6:2,Side*23,Pull?5:3),Hip+FVector(16-Shift,Side*37,9),Off);
        }
        else if (FreeHand)
            Wrist=Hip+FVector(55-78*T,-51,35+13*Arch);
        else
            Wrist=FMath::Lerp(Wrist,Hip+FVector(28-18*Side,Side*32,22),Release);
        Wrist+=FVector(-17,Side*4,-19*Traverse.Slip)*Traverse.Slip;
        // Keep the hands on the same world edge when the first-person torso is pulled back.
        if (!Third && !FreeHand && !ViewGrip) Pose[A].AddToTranslation(FVector(-Shift*.8,0,0));
        Chain(A,B,C,Wrist,ViewGrip ? FVector(-.48,Side*.98,-1.2) : FVector(-.8,Side*.92,-.42));
        const FVector Fingers=Bones[Joint(TEXT("middle_01"))].Rest.GetLocation()-Bones[C].Rest.GetLocation();
        const FVector Across=Bones[Joint(TEXT("pinky_01"))].Rest.GetLocation()-Bones[Joint(TEXT("index_01"))].Rest.GetLocation();
        const auto Basis=FRotationMatrix::MakeFromXY(Fingers,Across*Side).ToQuat();
        FQuat Palm = FRotator(10-37*Release,Side*12,Side*(FreeHand?66:Release*48)).Quaternion();
        if (ViewGrip) Palm=FRotator((Pull?-15:-4)-18*Release+30*Traverse.Slip,-Side*15,Side*40*Release).Quaternion();
        Pose[C].SetRotation(Palm*Basis.Inverse()*Bones[C].Rest.GetRotation());
    }
}
