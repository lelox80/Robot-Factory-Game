#include "FactoryGame.h"

#if !UE_BUILD_SHIPPING
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
// Probe only the live collision scene. In particular this still works without
// a navmesh and does not teleport the playable character or move any scenery.
struct FOpeningRouteProbe
{
    FFactoryGame& Game;
    FCollisionQueryParams Query;
    FCollisionShape Shape;
    FVector Centre;
    bool bPassed = true;
    FVector Aim = FVector::ZeroVector;
    FHitResult Contact;
    FVector Obstacle = FVector::ZeroVector;
    FString Problem;

    explicit FOpeningRouteProbe(FFactoryGame& Owner)
        : Game(Owner), Query(NAME_None,false,Owner.Pawn),
          Shape(FCollisionShape::MakeCapsule(Owner.Pawn->GetSimpleCollisionRadius(),
                                               Owner.Pawn->GetSimpleCollisionHalfHeight())),
          Centre(0,0,Owner.Pawn->GetSimpleCollisionHalfHeight()+3.)
    {
        Query.bFindInitialOverlaps = true;
    }

    FVector Mark(FName Key)
    {
        if (AStaticMeshActor* Actor = Game.Bindings().FindRef(Key); IsValid(Actor))
            return Actor->GetActorLocation();
        const FString Missing = FString::Printf(TEXT("Opening route marker missing: %s"),*Key.ToString());
        Game.Expect(false,*Missing);
        bPassed = false;
        return FVector::ZeroVector;
    }

    void Begin(FVector Target)
    {
        Aim = Target;
        Problem.Reset();
        Contact = FHitResult();
    }

    bool Block(const TCHAR* Reason, FVector P, const FHitResult& Hit)
    {
        Contact = Hit;
        Obstacle = P;
        Problem = Reason;
        return false;
    }

    void Report(const FString& Label, bool Passed)
    {
        if (!Passed)
        {
            bPassed = false;
            const auto* Primitive = Contact.GetComponent();
            const auto* Mesh = Cast<UStaticMeshComponent>(Primitive);
            const auto* Batch = Cast<UInstancedStaticMeshComponent>(Primitive);
            FTransform Item;
            FString Transform;
            if (Batch && Contact.Item!=INDEX_NONE && Batch->GetInstanceTransform(Contact.Item,Item,true))
                Transform = Item.ToString();
            UE_LOG(LogTemp,Error,TEXT("Opening route [%s] %s target=%s sample=%s actor=%s component=%s mesh=%s item=%d instance=%s impact=%s normal=%s penetration=%.2f cm"),
                *Label,*Problem,*Aim.ToString(),*Obstacle.ToString(),*GetNameSafe(Contact.GetActor()),
                *GetNameSafe(Primitive),*GetNameSafe(Mesh ? Mesh->GetStaticMesh() : nullptr),
                Contact.Item,*Transform,*Contact.ImpactPoint.ToString(),*Contact.ImpactNormal.ToString(),
                double(Contact.PenetrationDepth));
        }
        Game.Expect(Passed,*Label);
    }

    bool Support(FVector& P, double Margin)
    {
        FHitResult Hit;
        const FVector Z(0,0,Margin);
        if (!Game.World->LineTraceSingleByChannel(Hit,P+Z,P-Z,ECC_Pawn,Query))
            return Block(TEXT("no supporting floor"),P,Hit);
        if (!Game.Movement->IsWalkable(Hit))
            return Block(TEXT("unwalkable surface"),P,Hit);
        P.Z = Hit.ImpactPoint.Z;
        return true;
    }

    bool Sweep(FVector A, FVector B, bool bAllowStep = false)
    {
        FHitResult Hit;
        auto Clear = [&](double Rise)
        {
            const FVector Offset = Centre+FVector(0,0,Rise);
            return !Game.World->SweepSingleByChannel(Hit,A+Offset,B+Offset,FQuat::Identity,ECC_Pawn,Shape,Query);
        };
        if (Clear(0)) return true;
        // The leading round edge can touch the next riser before the axis
        // crosses it. Only retry a low contact on a known flight of stairs.
        if (bAllowStep && (Hit.bStartPenetrating || Hit.ImpactPoint.Z <= FMath::Max(A.Z,B.Z)+20.) &&
            Clear(28.))
            return true;
        return Block(TEXT("capsule blocked"),B,Hit);
    }

    void Spawn(FName Key)
    {
        const FVector Feet = Mark(Key);
        Begin(Feet);
        FVector Floor = Feet;
        const bool Ok = Support(Floor,4.) && Sweep(Feet,Feet+FVector(0,0,.1));
        Report(FString::Printf(TEXT("Opening standing room and floor at %s"),*Key.ToString()),Ok);
    }

    // An observed landing always needs a floor. A ladder, a jump and a
    // collapsed panel deliberately have parts with no support in midair.
    void Air(FName From, FName To, bool bLadder = false)
    {
        const FVector A = Mark(From), B = Mark(To);
        Begin(B);
        const FVector Crest(A.X,A.Y,B.Z);
        const bool Ok = bLadder ? Sweep(A,Crest) && Sweep(Crest,B) : Sweep(A,B);
        Report(FString::Printf(TEXT("Opening clearance %s to %s"),*From.ToString(),*To.ToString()),Ok);
    }

    bool Walk(FVector A, FVector B)
    {
        const bool Stairs = FMath::Abs(B.Z-A.Z)>4.;
        FVector Previous = A;
        if (!Support(Previous,4.)) return false;
        // Straight spans only. No path search. Sample stairs more finely
        // than the shortest tread so a missing step is visible to the test.
        const int32 Count = FMath::Max(1,FMath::CeilToInt32(FVector::Dist2D(A,B)/(Stairs ? 20. : 52.)));
        for (int32 I=1; I<=Count; ++I)
        {
            FVector P = FMath::Lerp(A,B,double(I)/Count);
            if (Stairs) P.Z = Previous.Z;
            if (!Support(P,Stairs ? 23. : 4.)) return false;
            if (Stairs && !Sweep(Previous,P,true)) return false;
            Previous = P;
        }
        if (FMath::Abs(Previous.Z-B.Z)>4.)
            return Block(TEXT("wrong landing height"),Previous,FHitResult());
        return Stairs || Sweep(A,B);
    }

    void Route(const TCHAR* Label, std::initializer_list<FVector> Points)
    {
        FVector Previous = *Points.begin();
        for (auto P=Points.begin()+1; P!=Points.end(); ++P)
        {
            Begin(*P);
            if (!Walk(Previous,*P))
            {
                Report(Label,false);
                return;
            }
            Previous = *P;
        }
        Report(Label,true);
    }
};
}

bool CheckOpeningRoute(FFactoryGame& Game)
{
    FOpeningRouteProbe Q(Game);
    FVector Start[9];
    for (int32 I=0; I<int32(UE_ARRAY_COUNT(Start)); ++I)
    {
        const FName Key = Factory::Indexed(TEXT("Start"),I);
        Q.Spawn(Key);
        Start[I] = Q.Mark(Key);
    }
    for (FName Key : {FName("Climb0"),FName("Top0"),FName("Climb1"),FName("Top1")})
        Q.Spawn(Key);
    // Stand just in front of each panel, using the local +X of its fixture.
    auto Panel = [&](FName Key, double Floor)
    {
        FVector P = Q.Mark(Key);
        if (const auto* Actor = Game.Bindings().FindRef(Key))
            P += Actor->GetActorForwardVector()*115.;
        P.Z = Floor;
        return P;
    };

    const FVector Outside = Q.Mark("Outside"), Base = Q.Mark("Climb0");
    const FVector Window = Panel("BoothWindow",Start[1].Z);
    const FVector OfficeTurn(Window.X,Outside.Y,Window.Z);
    const FVector Call=Panel("DoorPanel",Outside.Z);
    Q.Route(TEXT("Cable around the corner and into the electrical room"),
        {Start[0],Call,Q.Mark("Walk4"),Q.Mark("Walk5"),Q.Mark("Walk6"),Q.Mark("Walk7"),Q.Mark("Walk8"),Q.Mark("CheckFuse")});
    Q.Route(TEXT("Staff room and return to the fire escape"),
            {Q.Mark("CheckPorch"),Outside,Start[1],OfficeTurn,Window,OfficeTurn,Outside,{Base.X,Outside.Y,Base.Z},Base});
    Q.Route(TEXT("Independent approach to the throw"),
            {Start[0],Q.Mark("CheckApproach"),Q.Mark("CheckCollect"),Q.Mark("CheckCast"),Base});
    Q.Air("Climb0","Top0",true);
    Q.Air("Top0","Climb1");
    Q.Air("Climb1","Top1",true);
    const FVector Upper = Q.Mark("Top1");
    Q.Route(TEXT("Vent roof and narrow ledge"),{Upper,Q.Mark("RoofTurn"),Q.Mark("RoofCorner"),Q.Mark("Sill"),Q.Mark("Breach")});
    const FVector Lip=Q.Mark("BreachLip"), Above(Start[2].X,Start[2].Y,Lip.Z);
    Q.Begin(Lip);
    Q.Report(TEXT("Drop through the breach onto the damaged bridge"),
             Q.Sweep(Q.Mark("Breach"),Lip) && Q.Sweep(Lip,Above) && Q.Sweep(Above,Start[2]));
    Q.Air("Start2","Snap");
    Q.Air("Snap","DropZone");
    Q.Route(TEXT("Packing conveyor landing"),{Q.Mark("DropZone"),Start[3]});

    const FVector Lower(Start[3].X,Start[3].Y+175.,Start[4].Z);
    const FVector Edge(Lower.X,Lower.Y,Start[3].Z);
    Q.Begin(Lower);
    Q.Report(TEXT("Step off packing conveyor"),Q.Sweep(Start[3],Edge) && Q.Sweep(Edge,Lower));
    const FVector FootOffice=Q.Mark("OfficeBase"), TopOffice=Q.Mark("OfficeTop"), Phone=Q.Mark("Phone");
    const FVector Desk(TopOffice.X,Phone.Y+100.,TopOffice.Z);
    const FVector Switch=Panel("BypassSwitch",TopOffice.Z);
    const FVector West(TopOffice.X-310,Start[4].Y,Lower.Z);
    const FVector East(TopOffice.X+228,Start[4].Y,Lower.Z);
    const FVector Back(TopOffice.X,TopOffice.Y-215,TopOffice.Z);
    Q.Route(TEXT("Approach the office stairs through machinery"),
            {Lower,{Lower.X,West.Y,Lower.Z},West,{West.X,FootOffice.Y,Lower.Z},FootOffice});
    Q.Route(TEXT("Office phone and bypass control on upper floor"),
            {FootOffice,TopOffice,Desk,Switch});
    Q.Route(TEXT("Return down the office stairs to inspection"),
            {Switch,Back,TopOffice,FootOffice,{East.X,FootOffice.Y,Lower.Z},East,Start[4]});

    const FVector Turn=Q.Mark("Route0_2"), Terminal=Q.Mark("TransferScreen0");
    const FVector Operator(Terminal.X-110,Terminal.Y,Start[5].Z);
    Q.Route(TEXT("Sealed storage approach and alternate aisles"),
            {Start[4],Q.Mark("ControlStand"),Start[4],Q.Mark("Aisle0"),Q.Mark("Aisle1"),
             Q.Mark("Aisle2"),Q.Mark("Aisle3"),Q.Mark("Aisle4"),Q.Mark("Aisle5"),Q.Mark("Aisle6"),Operator,Start[5]});
    Q.Route(TEXT("Transfer, escape stair and fire door"),
            {Start[5],Turn,Q.Mark("Route0_4"),Q.Mark("Route0_6"),Start[6]});
    Q.Route(TEXT("Control room to high bay"),{Start[6],Start[7]});

    const FVector Foot = Q.Mark("Blackout"), Lane = Q.Mark("Route3_1"), Crane = Q.Mark("Route3_0");
    Q.Route(TEXT("Observation deck down to picking lane"),
            {Start[7],{Start[7].X,Foot.Y,Start[7].Z},Foot,{Lane.X,Foot.Y,Foot.Z},Lane});
    const FVector C = Q.Mark("Route1_0"), D = Q.Mark("Route1_3"), Fuse = Q.Mark("Fuse");
    const double Cross = FMath::Lerp(Foot.Y,C.Y,1./3.);
    Q.Route(TEXT("Deep storage to optional lighting circuit"),
            {Lane,{Lane.X,Cross,Lane.Z},{C.X,Cross,C.Z},C,D,{Fuse.X,D.Y,Fuse.Z},Fuse});
    const FVector DeskTop(Start[8].X,Crane.Y,Start[8].Z);
    Q.Route(TEXT("Picking lane and crane stairs"),{Lane,Crane,DeskTop,Start[8]});
    Q.Route(TEXT("Crane stair return to floor"),{Start[8],DeskTop,Crane,Lane});
    const FVector Clear = Q.Mark("Clear");
    Q.Route(TEXT("Return through raised S4 lift"),{Lane,{Clear.X,Lane.Y,Lane.Z},Clear});
    return Q.bPassed;
}
#endif
