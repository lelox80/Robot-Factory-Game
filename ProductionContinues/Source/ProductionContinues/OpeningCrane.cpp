#include "OpeningCrane.h"
#include "FactoryGame.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
constexpr double GripReach=105.;
constexpr double GripDepth=145.;
constexpr double Skin=.65; // cm inside the contact face; adjoining decks and stacked lids touch.
constexpr double Cruise=535., HighCruise=1500.;
constexpr double RackTop=1260., OverflightMargin=18.;
constexpr double XMin=14800., XMax=21200., YMin=-1213., YMax=2320.;
constexpr double Entrance=XMin+100.;
const FVector Up(0,0,1);

void PlacePart(AStaticMeshActor* Body,FVector Point)
{
    Body->SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics);
}
}

bool FOpeningCrane::Setup(FFactoryGame& Game)
{
    if (!Game.Require({"Gantry0","Cab0","CabControl","CabAuto","CabManual","Grab0",
                       "Freight0","CargoLift","TransferA","TransferB","IntakeLoad"}) ||
        !Game.RequireSeries(TEXT("Wire"),4)) return false;

    G=&Game;
    Parts.Reset();
    Cases.Reset();
    CabinQuery=FCollisionQueryParams(SCENE_QUERY_STAT(OpeningCab),false,Game.Pawn);
    auto AddPart=[this](FName Name,ERig Joint)
    {
        auto* A=G->Part(Name);
        Parts.Add(FPart{A,A->GetActorLocation(),Joint});
        if (Joint==ERig::Cabin && A->GetStaticMeshComponent()->IsCollisionEnabled())
            CabinQuery.AddIgnoredActor(A);
    };
    auto Series=[this,&AddPart](const TCHAR* Prefix,ERig Joint)
    {
        for (int I=0;;++I)
        {
            FName Name=Factory::Indexed(Prefix,I);
            if (!G->Bindings().Contains(Name)) break;
            AddPart(Name,Joint);
        }
    };
    Series(TEXT("Gantry"),ERig::Bridge);
    Series(TEXT("Cab"),ERig::Cabin);
    Series(TEXT("Grab"),ERig::Head);
    Series(TEXT("Wire"),ERig::Rope);
    for (FName Name : {FName("CabControl"),FName("CabAuto"),FName("CabManual")})
        AddPart(Name,ERig::Cabin);

    auto AddCase=[this](FName Name)
    {
        auto* A=G->Part(Name);
        const UStaticMesh* Mesh=A->GetStaticMeshComponent()->GetStaticMesh();
        if (!Mesh) return false;
        // A pivot is not necessarily at the footprint centre. Retain the authored
        // offset and scale, including cases rotated through a quarter turn.
        const FBox Box=Mesh->GetBoundingBox().TransformBy(A->GetActorTransform());
        if (!Box.IsValid || Box.GetExtent().GetMin()<=Skin) return false;
        const FVector Top=Box.GetCenter()+Up*Box.GetExtent().Z;
        Cases.Add(FCase{A,Name,A->GetActorLocation(),A->GetActorLocation()-Top,Box.GetExtent(),Top});
        return true;
    };
    for (int I=0;;++I)
    {
        FName Name=Factory::Indexed(TEXT("Freight"),I);
        if (!Game.Bindings().Contains(Name)) break;
        if (!AddCase(Name)) return false;
    }
    Gate=Cases.Num();
    if (!AddCase("CargoLift")) return false;
    // Keep the walk-through volume fixed to the original doorway. The case itself
    // is ordinary freight, so a different load can obstruct the passage too.
    const FCase& Door=Cases[Gate];
    const double Radius=Game.Pawn->GetSimpleCollisionRadius()+3.;
    const double Height=Game.Pawn->GetSimpleCollisionHalfHeight()*2.+5.;
    const FVector Threshold=Door.Top-Up*Door.Height();
    const FVector Margin(Radius,Door.Extent.Y+Radius,0.);
    Passage=FBox(Threshold-Margin,Threshold+Margin+Up*Height);
    Home=Game.Part("Grab0")->GetActorLocation()-Up*50.;
    Deck=Game.Part("Cab0")->GetActorLocation()+Up*4.;
    const auto* Wire=Game.Part("Wire0");
    RopeTop=Wire->GetActorLocation().Z+Wire->GetActorScale3D().Z*50.;
    Pickup=Game.Part("IntakeLoad")->GetActorLocation();
    Bays[0]=Game.Part("TransferA")->GetActorLocation();
    Bays[1]=Game.Part("TransferB")->GetActorLocation();
    Reset();
    return true;
}

void FOpeningCrane::Reset(bool Intake)
{
    if (!G) return;
    Auto=true;
    Centering=CanGrip=Releasing=VisitingEntrance=false;
    Stops=0;
    Deliveries=0;
    Position=Home;
    Speed=FVector::ZeroVector;
    Clutch(INDEX_NONE);
    for (auto& Box : Cases)
    {
        Box.Top=Box.Origin-Box.Offset;
        PlacePart(Box.Body,Box.Origin);
    }
    // The intake consignment is the actual first work order. Later checkpoints
    // use its regular transfer bay, keeping the crane approach at the catwalk.
    if (Intake)
    {
        FCase& Parcel=Cases[0];
        Parcel.Top=Pickup+Up*Parcel.Height();
        PlacePart(Parcel.Body,Parcel.Top+Parcel.Offset);
        Position=Parcel.Top+Up*368.;
    }
    G->Hide("CabAuto",false);
    G->Hide("CabManual",true);
    Pose(Home,true);
    FindTarget();
}

void FOpeningCrane::TakeOver()
{
    if (!G || !Auto) return;
    Auto=false;
    G->Hide("CabAuto",true);
    G->Hide("CabManual",false);
    // Keep the actual hook, velocity and any unfinished delivery under the operator.
}

bool FOpeningCrane::Clear() const
{
    if (!Cases.IsValidIndex(Gate)) return false;
    for (const FCase& Box : Cases)
    {
        const FVector Center=Box.Top-Up*Box.Extent.Z;
        if (Passage.Intersect(FBox(Center-Box.Extent,Center+Box.Extent))) return false;
    }
    return true;
}

void FOpeningCrane::Pose(FVector Before,bool Force)
{
    const FVector Shift=Position-Home;
    const bool X=Force || Before.X!=Position.X;
    const bool XY=X || Before.Y!=Position.Y;
    const bool Z=Force || Before.Z!=Position.Z;
    if (!XY && !Z) return;
    for (const FPart& Piece : Parts)
    {
        FVector Point=Piece.Origin;
        switch (Piece.Joint)
        {
        case ERig::Bridge:
            if (!X) continue;
            Point.X+=Shift.X;
            break;
        case ERig::Cabin:
            if (!XY) continue;
            Point+=FVector(Shift.X,Shift.Y,0);
            break;
        case ERig::Head:
            Point+=Shift;
            break;
        case ERig::Rope:
            Point+=FVector(Shift.X,Shift.Y,0);
            Point.Z=(RopeTop+Position.Z+100.)*.5;
            if (Z)
            {
                FVector Scale=Piece.Body->GetActorScale3D();
                Scale.Z=(RopeTop-Position.Z-100.)*.01;
                Piece.Body->SetActorScale3D(Scale);
            }
            break;
        }
        PlacePart(Piece.Body,Point);
    }
    if (Held!=INDEX_NONE)
    {
        FCase& Box=Cases[Held];
        Box.Top=Position;
        PlacePart(Box.Body,Position+Box.Offset);
    }
}

// Minkowski extrusion of the translating boxes along one axis. Test the entire
// interval, even on a long frame. The passenger belongs to the cabin, not the hook.
bool FOpeningCrane::Pass(FVector From,FVector To) const
{
    const FVector Mid=(From+To)*.5;
    const FVector Extra=(To-From).GetAbs()*.5;
    const auto Obstructed=[this](FVector Center,FVector Half,const FCollisionQueryParams& Query)
    {
        return G->World->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeBox(Half-FVector(Skin)),Query);
    };
    if (Extra.X>0 || Extra.Y>0)
    {
        const FVector CabMiddle=Deck+FVector(Mid.X-Home.X,Mid.Y-Home.Y,141);
        if (Obstructed(CabMiddle,FVector(160,130,149)+Extra,CabinQuery)) return false;
        const double Cable=(RopeTop-Mid.Z-100.)*.5;
        if (Obstructed(Mid+Up*(100.+Cable),FVector(96.4,66.4,Cable)+Extra,HookQuery)) return false;
    }
    if (Obstructed(Mid+Up*50.,FVector(160,100,50)+Extra,HookQuery)) return false;
    if (Held==INDEX_NONE) return true;
    const FVector Half=Cases[Held].Extent;
    return !Obstructed(Mid-Up*Half.Z,Half+Extra,HookQuery);
}

bool FOpeningCrane::FreeTop(int Index) const
{
    const FCase& A=Cases[Index];
    for (int I=0;I<Cases.Num();++I)
    {
        if (I==Index || I==Held) continue;
        const FCase& B=Cases[I];
        if (B.Top.Z<=A.Top.Z+Skin) continue;
        const FVector Delta=(B.Top-A.Top).GetAbs();
        if (Delta.X<A.Extent.X+B.Extent.X-Skin && Delta.Y<A.Extent.Y+B.Extent.Y-Skin)
            return false;
    }
    return true;
}

// The lid of another case is handled separately. For a structural landing,
// require level support at centre, corners and edge midpoints across tile seams.
bool FOpeningCrane::DeckBelow(FVector& Contact) const
{
    const FCase& Box=Cases[Held];
    const FVector Foot=Position-Up*Box.Height();
    const FVector X(Box.Extent.X-2.,0,0), Y(0,Box.Extent.Y-2.,0);
    Contact=Position;
    int Count=0;
    for (const FVector& Offset : {FVector::ZeroVector,X,-X,Y,-Y,X+Y,X-Y,-X+Y,-X-Y})
    {
        FHitResult Hit;
        const FVector P=Foot+Offset;
        if (!G->World->LineTraceSingleByChannel(Hit,P+Up*2.,P-Up*2200.,ECC_Pawn,HookQuery) ||
            Hit.bStartPenetrating || Hit.ImpactNormal.Z<.995 || !Hit.GetComponent() ||
            Hit.GetComponent()->Mobility!=EComponentMobility::Static) return false;
        const double Height=Hit.ImpactPoint.Z+Box.Height();
        if (Count++==0) Contact.Z=Height;
        else if (FMath::Abs(Contact.Z-Height)>Skin) return false;
    }
    // Keep an imprecise floor trace from requesting a stroke below the hard stop.
    Contact.Z=FMath::Max(Contact.Z,Bays[0].Z+Box.Height());
    return true;
}

void FOpeningCrane::FindTarget()
{
    Candidate=INDEX_NONE;
    CanGrip=false;
    Aim=Position;
    const bool Loaded=Held!=INDEX_NONE;
    double Best=Loaded?GripReach*GripReach:MAX_dbl;
    for (int I=0;I<Cases.Num();++I)
    {
        if (I==Held) continue;
        const FCase& Box=Cases[I];
        const double Score=(Box.Top-Position).SizeSquared2D();
        if (Score>Best) continue;
        if (Loaded)
        {
            // Centre each stack. An oversize container cannot balance on a small parcel.
            const FVector Size=Cases[Held].Extent;
            if (Size.X>Box.Extent.X+Skin || Size.Y>Box.Extent.Y+Skin) continue;
        }
        if (!FreeTop(I)) continue;
        Candidate=I;
        Aim=Box.Top;
        if (Loaded) Aim.Z+=Cases[Held].Height();
        Best=Score;
    }
    if (Candidate==INDEX_NONE)
    {
        if (!Loaded) return;
        if (!DeckBelow(Aim))
        {
            Aim=Position;
            return;
        }
    }
    const FVector Offset=Aim-Position;
    if (Offset.SizeSquared2D()>GripReach*GripReach || Offset.Z < -GripDepth || Offset.Z>Skin ||
        Aim.Z>RopeTop-125. || Aim.X<XMin || Aim.X>XMax || Aim.Y<YMin || Aim.Y>YMax) return;

    // Check exactly the same two horizontal strokes then descent as the coupler.
    const FVector X(Aim.X,Position.Y,Position.Z), XY(Aim.X,Aim.Y,Position.Z);
    CanGrip=Pass(Position,X) && Pass(X,XY) && Pass(XY,Aim);
}

void FOpeningCrane::Clutch(int Index)
{
    Held=Index;
    HookQuery=FCollisionQueryParams(SCENE_QUERY_STAT(OpeningHook),false);
    if (Held!=INDEX_NONE) HookQuery.AddIgnoredActor(Cases[Held].Body);
    Centering=false;
}

// Freight0 is the work order. Return the empty spreader above the slings before
// engaging it for the reverse run. Every phase ends on a real position or latch.
FVector FOpeningCrane::AutoGoal() const
{
    const FCase& Parcel=Cases[0];
    if (Releasing) return Parcel.Top+Up*210.;
    const FVector Goal=Held==INDEX_NONE?Parcel.Top:Bays[(Deliveries+1)%2]+Up*Parcel.Height();
    if (Position.X==Goal.X && Position.Y==Goal.Y) return Goal;
    // The westbound run crosses both banks above the racking. Stay at this
    // height on the return until the delivery point is directly underneath.
    const bool LongHaul=VisitingEntrance || (Held==0 && !Deliveries && Position.X<Bays[0].X);
    const double High=FMath::Max(HighCruise,RackTop+Parcel.Height()+OverflightMargin);
    const double Transit=Bays[0].Z+(LongHaul?High:Cruise);
    if (Position.Z<Transit) return FVector(Position.X,Position.Y,Transit);
    // Keep the full-size case on the intake centreline in both directions
    // until it is clear of the return stair and can align with the scale.
    if (VisitingEntrance) return FVector(Entrance,Pickup.Y,Position.Z);
    if (Position.X<Pickup.X) return FVector(Goal.X,Pickup.Y,Position.Z);
    return FVector(Goal.X,Goal.Y,Position.Z);
}

void FOpeningCrane::Drive(double Dt,FVector Request,bool Guided)
{
    const bool Loaded=Held!=INDEX_NONE;
    // Keep the familiar boarding speed near the gallery, run fast in the long aisle.
    const double AutoRate=Position.X<Bays[0].X-200.?380.:178.;
    const FVector Rates=Auto?FVector(AutoRate,165,Loaded?185:245):
        (Centering?FVector(185,185,170):(Loaded?FVector(250,220,165):FVector(335,285,230)));
    const double Accel=Loaded?690.:980.;
    const double Floor=Bays[0].Z+(Loaded?Cases[Held].Height():0.);
    const FVector Lower(XMin,YMin,Floor);
    const FVector Upper(XMax,YMax,RopeTop-125.);
    for (int Axis=0;Axis<3;++Axis)
    {
        double& V=Speed[Axis];
        const double P=Position[Axis];
        const double Gap=Request[Axis]-P;
        double Desired=FMath::Clamp(Request[Axis],-1.,1.)*Rates[Axis];
        if (Guided)
        {
            const double Brake=FMath::Sqrt(2.*Accel*FMath::Abs(Gap));
            Desired=FMath::Sign(Gap)*FMath::Min(Brake,Rates[Axis]);
        }
        V+=FMath::Clamp(Desired-V,-Accel*Dt,Accel*Dt);
        double Step=V*Dt;
        if (Guided && (Gap==0 || (Step*Gap>0 && FMath::Abs(Step)>=FMath::Abs(Gap))))
        {
            Step=Gap;
            V=0;
        }
        if (Step==0) continue;
        FVector Next=Position;
        const double Wanted=Guided && Step==Gap?Request[Axis]:P+Step;
        Next[Axis]=FMath::Clamp(Wanted,Lower[Axis],Upper[Axis]);
        bool Stopped=Next[Axis]!=Wanted;
        if (Next[Axis]!=P && !Pass(Position,Next))
        {
            // Only trim the offending axis. Leave a small separation for reversing
            // and sliding along a wall; never warp through it to a snap target.
            double Free=0, Hit=1;
            const FVector Travel=Next-Position;
            for (int I=0;I<7;++I)
            {
                const double T=.5*(Free+Hit);
                if (Pass(Position,Position+Travel*T)) Free=T;
                else Hit=T;
            }
            Next=Position+Travel*FMath::Max(0.,Free-Skin/FMath::Abs(Travel[Axis]));
            Stopped=true;
        }
        if (Stopped)
        {
            Stops|=uint8(1u<<Axis);
            V=0;
        }
        Position=Next;
    }
}

void FOpeningCrane::Update(double Dt,FVector Input,bool Grip)
{
    if (!G) return;
    Stops=0;
    if (!Auto && Grip)
    {
        if (Centering) Centering=false;
        else if (CanGrip)
        {
            GripPoint=Aim;
            Centering=true;
            Speed=FVector::ZeroVector;
        }
    }
    const FVector Before=Position;
    const bool Guided=Auto || Centering;
    FVector Goal=Input;
    if (Auto) Goal=AutoGoal();
    else if (Centering)
    {
        Goal=GripPoint;
        if (Position.X!=Goal.X) Goal.Y=Position.Y;
        if (Position.X!=Goal.X || Position.Y!=Goal.Y) Goal.Z=Position.Z;
    }
    Drive(FMath::Clamp(Dt,0.,.1),Goal,Guided);
    Pose(Before);
    FindTarget();

    if (Auto)
    {
        if (Releasing && Position==Goal) Releasing=false;
        else if (VisitingEntrance && Position.X==Entrance) VisitingEntrance=false;
        else if (!Releasing && Position==Goal && CanGrip && Aim.Equals(Position,.01))
        {
            if (Held==INDEX_NONE && Candidate==0)
            {
                Clutch(0);
                // First complete a local round trip, then alternate long outbound
                // orders and short returns. The hoist never waits for a timer.
                VisitingEntrance=Deliveries>=2 && Deliveries%2==0;
            }
            else if (Held==0 && Candidate==INDEX_NONE)
            {
                Clutch(INDEX_NONE);
                ++Deliveries;
                Releasing=true;
            }
        }
        else return;
    }
    else if (Centering)
    {
        if (Stops) Centering=false;
        if (Position!=GripPoint) return;
        Centering=false;
        if (!CanGrip || !Aim.Equals(Position,.01)) return;
        Clutch(Held==INDEX_NONE?Candidate:INDEX_NONE);
    }
    else return;
    FindTarget();
}
