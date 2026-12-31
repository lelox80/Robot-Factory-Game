#include "Robot.h"
#include "SecurityDoor.h"

// The drill uses the real guard. Normal pursuit uses the same approach, swing and impact.
void FRobot::BeginDoorDrill()
{
    if (!Passage || !TakeControl()) return;
    ReleaseControl();
    Position=FVector2D(Passage->Center())-FVector2D(0,495);
    Floor=Passage->Center().Z;
    Heading=UE_DOUBLE_PI*.5;
    Phase=Blend=0;
    bWalking=true;
    Drill=true;
    MoveRig(0,0,Heading,true);
}

void FRobot::EndDoorDrill()
{
    ClearIntent();
    if (Frame>=216) MoveRig(0,0,Heading,true);
}

bool FRobot::AtPassage(double Dt,FVector2D Next,bool Pursuing)
{
    if (!Passage || Passage->Broken()) { BlowTime=0; return false; }
    const FVector2D Center(Passage->Center());
    const FVector2D ToDoor=Center-Position;
    if (FMath::Abs(ToDoor.X)>165 || FMath::Abs(ToDoor.Y)>175)
    {
        BlowTime=0;
        return false;
    }
    const bool Block=Passage->Blocks();
    const double Range=92.;
    const bool Crosses=ToDoor.Y*(Next.Y-Center.Y)>0;
    const bool Contact=Passage->Intersects(Position,Next,32.);
    if (BlowTime<=0 && !(Crosses && Block) && !Contact) return false;
    if (BlowTime>0 && !Pursuing) BlowTime=0;
    if (!Block && !Contact) { BlowTime=0; return false; }
    const double Side=ToDoor.Y>=0 ? 1. : -1.;
    const double Before=Heading;
    Heading+=FMath::Clamp(FMath::UnwindRadians(Side*UE_DOUBLE_PI*.5-Heading),-4.8*Dt,4.8*Dt);
    const FVector2D Stand=Center-FVector2D(0,Side*(Passage->Obstructed() && Side<0 ? 141. : Range));
    const FVector2D Offset=Stand-Position;
    if (Offset.Size()>2. && BlowTime<=0)
    {
        const double Step=FMath::Min(Offset.Size(),(Pursuing?158.:74.)*Dt);
        const FVector2D NewPlace=Position+Offset.GetSafeNormal()*Step;
        if (!Passage->Intersects(Position,NewPlace,25.) || Offset.Size()<40.)
        {
            Position=NewPlace;
            MoveRig(Dt,Step,Before,false);
            return true;
        }
    }
    if (!Pursuing)
    {
        BlowTime=0;
        if (!Passage->Obstructed()) Passage->OpenForPatrol(Position);
        else if (Patrol.Num())
        {
            // Stay on the near side of a barricade while patrolling.
            RouteIndex=Patrol.IndexOfByPredicate([&](const FVector& P){return (P.Y-Center.Y)*Side < -300.;});
            Repath=0;
        }
        MoveRig(Dt,0,Before,true);
        return true;
    }
    if (!Block)
    {
        Passage->OpenForPatrol(Position);
        BlowTime=0;
        MoveRig(Dt,0,Before,true);
        return true;
    }

    // Reuse the authored left and right hammer poses. Apply damage only when the fist lands.
    // A reset during recovery can put the door back at zero damage.
    const int Cycle=FMath::Max(0,Passage->Blows()-(BlowTime>=15.?1:0))%2;
    const int ContactFrame=Hits[Cycle];
    const double Old=BlowTime;
    BlowTime+=Dt*24.;
    const double Clip=ContactFrame-15.+FMath::Min(BlowTime,23.);
    Pose(Frames[FMath::FloorToInt(Clip)],FTransform(FQuat(FVector::UpVector,Heading-UE_DOUBLE_PI/2),
        FVector(Position,Floor+1.)));
    if (Old<15. && BlowTime>=15.)
    {
        if (Passage->Strike(Position)) { BlowTime=0; Repath=0; }
    }
    if (BlowTime>=25.) BlowTime=0;
    if (!Drill && Last) Memory=FMath::Max(Memory,1.8);
    return true;
}
