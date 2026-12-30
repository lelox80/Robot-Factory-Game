#include "ServiceDuct.h"
#include "FactoryGame.h"
#include "WorkerMovement.h"
#include "Engine/World.h"

using namespace Factory;

void FServiceDuct::Jump()
{
    if(!G) return;
    if(Busy()) EndClimb(true);
    G->Place({ToolAt.X,3655,98},90);
    G->Player->SetControlRotation({-38,90,0});
    G->bOpen=false;
}

void FServiceDuct::Reset()
{
    if(!G) return;
    const FVector P=G->Pawn->GetActorLocation();
    // Never close both ends on an operator who just used the debug reset inside.
    if(Busy() || (P.Y>3730 && P.Y<4290 && P.X>-3140 && P.X<-1710)) Jump();
    Equipped=Turning=false;
    Driver.Move(ToolAt+FVector(16,0,0),{});
    Driver.Show(true);
    for(auto& Port:Ports)
    {
        Port.Slide=Port.Released=0.;
        Port.Pose();
    }
}

void FServiceDuct::FGrate::Pose()
{
    const FVector Position=Center+FVector(Center.X<-2400?176.:-176.,0,0)*Smooth(Slide);
    Shutter.Move(Position,{});
    // The invisible collision slab travels with the metal, including during sliding.
    Blocker->SetActorLocation(Position);
    for(int I=0;I<4;++I)
    {
        const double Turn=FMath::Clamp(Released-I,0.,1.);
        Bolts[I].Show(Turn<1.);
        Bolts[I].Move(Screw(I),FRotator(Turn*540.,0,0));
    }
}

bool FServiceDuct::AimingAt(FVector Target,double Width,double Height,double Reach) const
{
    const FVector Delta=Target-G->Eye;
    const double Depth=Delta|G->Forward;
    if(Depth<0 || Depth>Reach) return false;
    const FVector Miss=Delta-G->Forward*Depth;
    if(FMath::Abs(Miss.X)>Width || Miss.Size()>FMath::Sqrt(Width*Width+Height*Height) ||
       FMath::Abs(Miss.Z)>Height || FMath::Abs(Miss.Y)>Height) return false;
    FHitResult Hit;
    if(!G->World->LineTraceSingleByChannel(Hit,G->Eye,Target,ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,G->Pawn))) return true;
    // At arm's length the first intersection can be far below the centre
    // of the high grille. Accept that grille's own face, never the partition.
    for(const auto& Port:Ports)
        if(Target.Equals(Port.Center)) return Hit.GetActor()==Port.Blocker;
    return false;
}

FString FServiceDuct::Loosen(FGrate& Port,double Dt,bool Inside)
{
    if(!Equipped) return TEXT("Vent cover  /  Find a screwdriver at the workbench");
    if(Turning)
    {
        const int I=int(Port.Released);
        const double Turn=Port.Released-I;
        // A double-ended captive fastener can be driven from the duct side too.
        Driver.Move(Port.Screw(I)+FVector(0,Inside?7.5:-7.5,0),
            FRotator(0,Inside?-90:90,(Inside?1.:-1.)*Turn*540.));
        Port.Released=FMath::Min(4.,Port.Released+Dt*1.9);
        Port.Pose();
        if(I<int(Port.Released))
        {
            G->Sound("Relay",.35f,1.35f);
            if(Port.Released>=4.)
            {
                Driver.Show(false);
                Turning=false;
                G->Sound("PlayerBoot",.45f,.68f);
                return TEXT("Cover released");
            }
        }
    }
    return FString::Printf(TEXT("Hold E or LMB  /  Unscrew cover     %d / 4"),int(Port.Released));
}

FString FServiceDuct::Tick(double Dt,bool Allow)
{
    if(!G) return {};
    if(Busy()) return Climb(Dt);
    for(auto& Port:Ports)
        if(Port.Released>=4. && !Port.Open())
        {
            Port.Slide=FMath::Min(1.,Port.Slide+Dt*1.6);
            Port.Pose();
            if(Port.Open()) G->Sound("Relay",.55f,.81f);
        }
    const FVector Position=G->Pawn->GetActorLocation();
    // A stand request made under the duct ceiling must not expand the capsule
    // mid-drop as the top of the capsule clears the header before the feet.
    if (Position.Y>3695 && Position.Y<=4240 && FMath::Abs(Position.X-Ports[0].Center.X)<76 &&
        Position.Z>100 && G->CurrentGait()==EGait::Crawl)
    {
        G->Stance=EGait::Crawl;
        G->Pressed.Remove(EKeys::C);
        G->HoldTime=-1;
        // Beyond the lip Unreal can still classify the round bottom of a
        // crawl capsule as perched on the wall. Transfer to gravity before
        // it rolls onto the vertical face. Keep normal swept collisions.
        if (Ports[0].Open() && Position.Y<Ports[0].Center.Y-12. && Position.Z>180. &&
            G->Movement->IsMovingOnGround() && G->Movement->Velocity.Y<=0.)
        {
            G->Movement->SetMovementMode(MOVE_Falling);
            G->Movement->Velocity.Y=FMath::Min(-108.,G->Movement->Velocity.Y);
        }
    }
    FGrate* Focus=nullptr;
    if(Allow && Position.Y>=3500 && Position.Y<4040)
        for(auto& Port:Ports)
            if(Port.Released<4. && FMath::Abs(Position.X-Port.Center.X)<129 && AimingAt(Port.Center,83,70,204))
                Focus=&Port;
    const bool UsingTool=Focus && Equipped && (G->Held.Contains(EKeys::E) || G->Held.Contains(EKeys::LeftMouseButton));
    if(Turning!=UsingTool) Driver.Show(UsingTool);
    Turning=UsingTool;
    if(!Allow) return {};
    if(Position.X<-3310 || Position.X>-1550 || Position.Y<3500 || Position.Y>4300) return {};
    if(!Equipped && AimingAt(ToolAt,31,24,181))
    {
        if(G->Hit(EKeys::E) || G->Hit(EKeys::LeftMouseButton))
        {
            Equipped=true;
            Driver.Show(false);
            G->Sound("Relay",.47f,1.24f);
            return TEXT("Screwdriver collected");
        }
        return TEXT("E or LMB  /  Take screwdriver");
    }
    const bool Inside=Position.Y>3790;
    if(Focus) return Loosen(*Focus,Dt,Inside);
    for(auto& Port:Ports)
    {
        if(!Port.Open() || FMath::Abs(Position.X-Port.Center.X)>129) continue;
        if(Inside || Position.Y<3600 || G->Forward.Y<.32) continue;
        if(&Port==&Ports[1])
            return G->CurrentGait()==EGait::Crawl?TEXT("Hold Shift  /  Crawl faster and louder"):TEXT("Hold C  /  Crawl");
        if(FMath::Abs(Position.X-Port.Center.X)>63 || Position.Y<3650) return TEXT("Approach the striped sill");
        if(G->CurrentGait()==EGait::Crawl || G->CurrentGait()==EGait::Sneak) return TEXT("C  /  Stand to climb");
        if(G->bExhausted) return TEXT("Catch your breath");
        if(G->Movement->IsMovingOnGround() && G->Hit(EKeys::SpaceBar))
        {
            BeginClimb();
            return Climb(Dt);
        }
        return TEXT("Space  /  Grab vent sill");
    }
    if(Inside && Position.X>=-3075 && Position.X<=-1775 && Position.Y<=4225)
    {
        if(Position.Y>4050) return {};
        if(Position.X>-1925 && G->Forward.Y>.4 && G->CurrentGait()==EGait::Crawl)
            return TEXT("Hold Shift  /  Crawl faster and louder");
        if(Position.X<-2925 && G->Forward.Y<-.4 && Ports[1].Open()) return TEXT("Tap C beyond the sill to stand");
        if(Position.X>-1925 && G->Forward.Y<-.4 && Ports[0].Open()) return TEXT("High drop");
    }
    return {};
}

void FServiceDuct::BeginClimb()
{
    Start=G->Pawn->GetActorLocation();
    View=G->Player->GetControlRotation().GetNormalized();
    Pull=Idle=0.;
    Strokes=0;
    G->Movement->StopMovementImmediately();
    G->Movement->DisableMovement();
    G->Player->SetIgnoreMoveInput(true);
    G->Player->SetIgnoreLookInput(true);
    G->HoldTime=-1;
    G->Sound("PlayerCloth",.62f);
}

void FServiceDuct::EndClimb(bool Abort)
{
    if(Abort)
    {
        G->Place(Start,View.Yaw);
        G->Player->SetControlRotation(View);
    }
    G->Movement->SetMovementMode(MOVE_Walking);
    G->Player->SetIgnoreMoveInput(false);
    G->Player->SetIgnoreLookInput(false);
    G->Sound("PlayerCloth",.75f,.88f);
    Pull=-1.;
}

FString FServiceDuct::Climb(double Dt)
{
    const bool Press=G->Pressed.Remove(EKeys::SpaceBar)>0;
    const bool Release=G->Pressed.Remove(EKeys::C)>0;
    if(Strokes<4)
    {
        Idle+=Dt;
        if(Release || Idle>6.)
        {
            EndClimb(true);
            return TEXT("Grip released");
        }
        if(Pull>=.18 && Press)
        {
            Idle=0.;
            ++Strokes;
            G->Sound("PlayerCloth",.56f,.76f+.08f*Strokes);
        }
    }
    Pull=FMath::Min(Strokes==4?1.:.27+.055*Strokes,Pull+Dt/1.8);
    const double Align=Smooth(Pull,0,.2);
    const double In=Smooth(Pull,.78,1.);
    const double Rise=Smooth(Pull,.27,.54);
    const double Sill=Ports[0].Center.Z-55;
    // At the lip tuck the knees before moving inward. Shrinking the capsule
    // preserves foot position. Match the ensuing eye drop to the body lift.
    if(Pull>=.54 && G->CurrentGait()!=EGait::Crawl)
    {
        G->Stance=EGait::Crawl;
        G->ChangeStance(EGait::Crawl);
    }
    const double Feet=FMath::Lerp(Start.Z-G->StandingHeight,Sill-170.,Align)
        +48.*Rise+124.*FMath::Clamp((Pull-.54)/.23,0.,1.);
    FVector Next=FMath::Lerp(Start,FVector(Ports[0].Center.X,3738,Start.Z),Align);
    Next.Y+=136*In;
    Next.Z=Feet+G->Pawn->GetSimpleCollisionHalfHeight();
    FHitResult Hit;
    G->Pawn->SetActorLocation(Next,true,&Hit,ETeleportType::TeleportPhysics);
    if(Hit.bBlockingHit)
    {
        EndClimb(true);
        return TEXT("Climb obstructed");
    }
    const double Pitch=FMath::Lerp(View.Pitch,12.,Align)-35.*Rise+20.*Smooth(Pull,.62,.97);
    G->Player->SetControlRotation({Pitch,FMath::Lerp(View.Yaw,90.,Align),0});
    if(Pull>=1.) EndClimb(false);
    if(Strokes==4) return {};
    return FString::Printf(TEXT("Tap Space  /  Pull up     %d / 4      C  /  Drop"),Strokes);
}

void FServiceDuct::Animate(FWorkerMovement& Worker,double Dt)
{
    // Borrow only the ledge pose and camera. The ordinary traversal planner
    // needs standing headroom and must never take ownership of the low opening.
    auto& Move=Worker.Rig.Traverse;
    TGuardValue<ETraverse> Kind(Move.Kind,ETraverse::PullUp);
    TGuardValue<double> Phase(Move.Phase,Pull);
    TGuardValue<FVector> Edge(Move.Edge,FVector(Ports[0].Center.X,3790,200));
    TGuardValue<FVector> Direction(Move.Forward,FVector::RightVector);
    TGuardValue<double> Slip(Move.Slip,0.);
    Worker.Animate(Dt,false);
}
