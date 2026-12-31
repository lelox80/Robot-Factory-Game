#include "Robot.h"
#include "SecurityDoor.h"
#include "Stations.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"

using namespace Factory;

double FRobot::SightFraction(FVector End) const
{
    FHitResult Hit;
    FCollisionQueryParams Params(NAME_None, false, Game->Pawn);
    Game->World->LineTraceSingleByChannel(Hit, FVector(Position, Floor + 162), End, ECC_Visibility, Params);
    return Hit.bBlockingHit ? Hit.Time : 1.;
}

namespace
{
// Manual driving and AI must agree on the projected floor and side of a wall.
const FVector RouteExtent(95,95,160);

UNavigationPath *RouteTo(UWorld *World, FVector Start, FVector End)
{
    auto *Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    FNavLocation A, B;
    if (!Nav || !Nav->ProjectPointToNavigation(Start, A, RouteExtent) ||
        !Nav->ProjectPointToNavigation(End, B, RouteExtent))
        return nullptr;
    return UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location);
}
}
bool FRobot::CanNavigate(FVector From, FVector To) const
{
    auto *Result = RouteTo(Game->World, From, To);
    return Result && Result->IsValid() && !Result->IsPartial();
}

FVector FRobot::Waypoint(FVector Destination, double Dt)
{
    // Do not request a new path every frame when following a moving player.
    FVector Start(Position, Floor);
    Repath -= Dt;
    const bool Replan = Repath <= 0 || FVector::DistSquared(Goal, Destination) > 90*90;
    if (Replan)
    {
        Repath = .38;
        Goal = Destination;
        Path.Reset();
        if (auto *Result = RouteTo(Game->World, Start, Goal); Result && Result->IsValid() &&
            (Last || !Result->IsPartial()))
            Path = Result->PathPoints;
    }
    while (Path.Num() && FVector::Dist2D(Path[0], Start) < 6)
        Path.RemoveAt(0);
    // The nearest patrol marker may be behind a closed passage or projected
    // onto our current polygon with no usable path. Retry at the normal rate.
    if (Replan && Path.IsEmpty() && !Last && Patrol.Num())
    {
        RouteIndex = (RouteIndex + 1) % Patrol.Num();
        Goal = Patrol[RouteIndex];
    }
    return Path.IsEmpty() ? Start : Path[0];
}

void FRobot::CancelSearch()
{
    Hiding->Inspect(INDEX_NONE, 0);
    SearchLocker = INDEX_NONE;
    bInvestigating = bWitnessed = false;
    Pause = SearchTime = Repath = 0;
    Last.Reset();
}

void FRobot::HearImpact(FVector Point)
{
    if (bControlled || Frame < 216 || Game->bPeaceful || bVisible || bWitnessed || Hiding->Checking >= 0)
        return;
    const FVector Start(Position, Floor);
    if (FVector::Dist(Start + FVector(0,0,162), Point) > (Vigilance > 0 ? 2400 : 1800))
        return;
    auto *Route = RouteTo(Game->World, Start, Point);
    if (!Route || !Route->IsValid() || Route->PathPoints.IsEmpty() ||
        FVector::Dist(Route->PathPoints.Last(), Point) > 210) return;
    CancelSearch();
    const FVector End = Route->PathPoints.Last();
    Last = FVector2D(End);
    LastFloor = End.Z;
    RouteIndex = -1;
    bInvestigating = true;
    SearchTime = 28;
    Vigilance = 35;
}

void FRobot::ApproachLocker(int Index)
{
    SearchLocker = Index;
    const FVector Stand = Hiding->Lockers[Index].Center.TransformPosition({172,0,0});
    Last = FVector2D(Stand);
    LastFloor = Stand.Z;
    RouteIndex = -1;
    SearchTime = 35;
    Pause = Repath = 0;
}

void FRobot::WitnessEntry(int Index)
{
    if (bControlled || !bVisible || Game->bPeaceful) return;
    CancelSearch();
    ApproachLocker(Index);
    bWitnessed = true;
    Vigilance = 35;
}

bool FRobot::GroundAt(FVector2D Point, FHitResult &Ground) const
{
    const FVector At(Point, Floor);
    return Game->World->LineTraceSingleByChannel(Ground, At + FVector(0,0,45), At - FVector(0,0,70),
        ECC_Visibility, FCollisionQueryParams(NAME_None, false, Game->Pawn));
}

void FRobot::Pilot(double Dt, FVector2D LocalForwardRight, double YawDegrees)
{
    if (!bControlled) return;
    const double OldHeading = Heading;
    Heading = FMath::DegreesToRadians(FRotator::NormalizeAxis(YawDegrees));
    const FVector2D Start = Position;
    const FVector2D Move = LocalForwardRight.GetClampedToMaxSize(1.).GetRotated(YawDegrees) * (155. * Dt);
    if (!Move.IsNearlyZero())
    {
        // Match the navigation agent's 34 cm radius and 190 cm clearance.
        // Live sweeps also cover moving doors and props absent from the navmesh.
        const auto Body = FCollisionShape::MakeCapsule(34.f, 86.f);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(TypeAPilot), false);
        for (auto *Link : Links)
            if (Link->GetStaticMeshComponent()->IsCollisionEnabled()) Query.AddIgnoredActor(Link);
        auto *Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Game->World);
        auto TryStep = [&](FVector2D Delta) {
            if (Delta.IsNearlyZero()) return;
            const FVector2D End = Position + Delta;
            FHitResult Ground;
            if (!GroundAt(End, Ground) || Ground.ImpactNormal.Z < .7 ||
                FMath::Abs(Ground.ImpactPoint.Z - Floor) > 18.) return;
            const double Height = Ground.ImpactPoint.Z;
            if (Game->World->SweepTestByChannel(FVector(Position, Floor + 104), FVector(End, Height + 104),
                FQuat::Identity, ECC_Pawn, Body, Query)) return;
            // Validate the short walk back onto the mesh without snapping
            // the driven position to it or projecting across a thin wall.
            FNavLocation Nearby;
            const FVector Feet(End, Height);
            if (!Nav || !Nav->ProjectPointToNavigation(Feet, Nearby, RouteExtent) ||
                FMath::Abs(Nearby.Location.Z - Height) > 24.) return;
            const double GapSq = FVector::DistSquared2D(Feet, Nearby.Location);
            if (GapSq > 75.*75.) return;
            if (GapSq > 1. &&
                Game->World->SweepTestByChannel(Feet + FVector(0,0,104), Nearby.Location + FVector(0,0,104),
                    FQuat::Identity, ECC_Pawn, Body, Query)) return;
            Position = End;
            Floor = Height;
        };
        // Sample support on long frames and allow sliding along a blocked axis.
        const int Segments = FMath::Max(1, FMath::CeilToInt32(Move.Size() / 16.));
        for (int i = 0; i < Segments; ++i)
        {
            TryStep({Move.X / Segments, 0});
            TryStep({0, Move.Y / Segments});
        }
    }
    MoveRig(Dt, (Position - Start).Size(), OldHeading, false);
}

void FRobot::Advance(double Dt, bool Concealed)
{
    if (Drill && Passage)
    {
        const auto Center=FVector2D(Passage->Center());
        if (AtPassage(Dt, Center+FVector2D(0,160),true)) return;
        // The training guard stops short of an observer who has not stepped back.
        const FVector2D Body(Game->Pawn->GetActorLocation());
        double End=Center.Y+160.;
        if (FMath::Abs(Body.X-Position.X)<80. && Body.Y>=Position.Y)
            End=FMath::Min(End,Body.Y-80.);
        const double Move=FMath::Clamp(End-Position.Y,0.,155.*Dt);
        Position.Y+=Move;
        MoveRig(Dt,Move,Heading,false);
        if (Position.Y>=End-1.) EndDoorDrill();
        return;
    }
    FVector2D Target(Game->Eye);
    auto Error = [&](FVector2D Point) {
        return Wrap(atan2(Point.Y - Position.Y, Point.X - Position.X) - Heading + UE_DOUBLE_PI, 2 * UE_DOUBLE_PI) -
               UE_DOUBLE_PI;
    };
    double Distance = (Position - Target).Size();
    const bool Alert = !Concealed && !Game->bPeaceful;
    if (Game->bPeaceful && (Last || Vigilance > 0 || bInvestigating || SearchLocker >= 0))
        ClearIntent();
    Vigilance = FMath::Max(0., Vigilance - Dt);
    bVisible = Alert && FMath::Abs(Error(Target)) < HalfFOV + (Vigilance > 0 ? .18 : 0.) && SightFraction(Game->Eye) >= 1.;
    const double Height = Game->Pawn->GetActorLocation().Z - Floor;
    bHeard = Alert && Game->NoiseRadius > 0 && FMath::Sqrt(Distance * Distance + Height * Height) <= Game->NoiseRadius * (Vigilance > 0 ? 1.45 : 1.);
    bCaught = bVisible && Distance <= 106 && FMath::Abs(Height) < 185;
    if (bVisible || (bHeard && !bWitnessed && Hiding->Checking < 0))
    {
        if (bInvestigating || SearchLocker >= 0) CancelSearch();
        RouteIndex = -1;
        Last = Target;
        LastFloor = Game->Pawn->GetActorLocation().Z - Game->Pawn->GetSimpleCollisionHalfHeight();
        Memory = bHeard && !bVisible ? 10 : 1.3;
    }
    else if (bInvestigating || SearchLocker >= 0)
    {
        if ((SearchTime -= Dt) <= 0) CancelSearch();
    }
    else if (!Alert || (Memory -= Dt) <= 0)
        Last.Reset();

    const bool WalkNow = !Last || bInvestigating || (SearchLocker >= 0 && !bWitnessed);
    bool Changed = bWalking != WalkNow;
    bWalking = WalkNow;
    if (Changed)
    {
        Phase = 0;
        Repath = 0;
    }
    const auto &Motion = bWalking ? Walk : Run;
    int Count = Motion.Cycles[0].Num();
    double Moved = 0, OldHeading = Heading;
    if (!Last && RouteIndex < 0 && Patrol.Num())
    {
        double Best = MAX_dbl;
        for (int i = 0; i < Patrol.Num(); ++i)
        {
            double Gap = FVector::DistSquared(FVector(Position,Floor), Patrol[i]);
            if (Gap < Best) { Best = Gap; RouteIndex = i; }
        }
    }
    if (Last || RouteIndex >= 0)
    {
        const FVector Destination = Last ? FVector(Last.GetValue(), LastFloor) : Patrol[RouteIndex];
        double Gap = FVector::Dist(FVector(Position, Floor), Destination);
        if (!Last && Gap < 24)
        {
            RouteIndex = (RouteIndex + 1) % Patrol.Num();
            Repath = 0;
        }
        else if (SearchLocker >= 0 && Gap < 48)
        {
            const auto &Slot = Hiding->Lockers[SearchLocker];
            const double Turn = Error(FVector2D(Slot.Center.GetLocation()));
            Heading += FMath::Clamp(Turn, -3 * Dt, 3 * Dt);
            if (FMath::Abs(Turn) < .14 && Hiding->Transition < 0)
            {
                const double Previous = Pause;
                Pause += Dt;
                if (Previous < .64 && Pause >= .64)
                    UGameplayStatics::PlaySoundAtLocation(Game->World, Game->Sounds["Latch"],
                        Slot.Center.GetLocation() + FVector(0,0,120), .85f*ListenerGain, .73f);
                Hiding->Inspect(SearchLocker, Smooth(Pause, .64, .98) - Smooth(Pause, 2., 2.65));
                if (Pause >= .98 && Hiding->bHidden && Hiding->Locker == SearchLocker)
                {
                    Hiding->PullOut(FVector(Position, Floor + 162));
                    CancelSearch();
                }
                else if (Pause >= 2.65) CancelSearch();
            }
        }
        else if (bInvestigating && Gap < 62)
        {
            Pause += Dt;
            Heading += 1.35 * cos(Pause * 2.1) * Dt;
            if (Pause >= 2.2)
            {
                int Candidate = INDEX_NONE;
                double Best = 480;
                for (int i = 0; i < Hiding->Lockers.Num(); ++i)
                {
                    const auto &Center = Hiding->Lockers[i].Center;
                    const FVector Stand = Center.TransformPosition({172,0,0});
                    const double Range = FVector::Dist(Center.GetLocation(), Destination);
                    if (Range < Best && CanNavigate(FVector(Position, Floor), Stand))
                    {
                        Best = Range;
                        Candidate = i;
                    }
                }
                CancelSearch();
                if (Candidate >= 0 && FMath::FRand() < .6f) ApproachLocker(Candidate);
            }
        }
        else if (Last && !bVisible && Gap < 16)
            Last.Reset();
        else
        {
            FVector Next = Waypoint(Destination, Dt);
            if (AtPassage(Dt,FVector2D(Next),!Game->bPeaceful && Last.IsSet())) return;
            FVector2D Delta = FVector2D(Next) - Position;
            double Angle = Error(Delta.Size() < 1 ? FVector2D(Destination) : FVector2D(Next));
            double Rate = bWalking ? 1.6 : 5.;
            Heading += FMath::Clamp(Angle, -Rate * Dt, Rate * Dt);
            if (FMath::Abs(Angle) < (bWalking ? .32 : .75) && Delta.Size() > .1)
            {
                double Speed = bWalking ? 74 : 24 * Motion.Stride / Count;
                Moved = FMath::Min3(Speed * Dt, Delta.Size(), FMath::Max(0., Gap - (bVisible ? 100. : 0.)));
                if (Passage && !Last && FMath::Abs(Position.Y-Passage->Center().Y)<240. &&
                    FMath::Abs(Position.X-Passage->Center().X)<170.)
                {
                    const auto Clearance=FVector2D(Game->Pawn->GetActorLocation())-Position;
                    if ((Clearance | Delta)>0) Moved=FMath::Min(Moved,FMath::Max(0.,Clearance.Size()-78.));
                }
                Position += Delta.GetSafeNormal() * Moved;
                FHitResult Ground;
                if (GroundAt(Position, Ground))
                    Floor = Ground.ImpactPoint.Z;
            }
        }
    }
    MoveRig(Dt, Moved, OldHeading, Changed);
}

void FRobot::MoveRig(double Dt, double Moved, double OldHeading, bool Changed)
{
    const auto &Motion = bWalking ? Walk : Run;
    const int Count = Motion.Cycles[0].Num();
    int Before = int(Phase), OldLevel = FMath::RoundHalfToEven(Blend * 5);
    Phase += Moved * Count / Motion.Stride;
    Blend = FMath::Clamp(Blend + (Moved > 0 ? 6 : -6) * Dt, 0., 1.);
    for (int i = Before + 1; i <= int(Phase); ++i)
    {
        if (i % Count != (bWalking ? 7 : 5) && i % Count != (bWalking ? 21 : 15))
            continue;
        FName Name = Indexed(bWalking ? TEXT("Metall_Gehen_") : TEXT("Metall_Rennen_"), StepIndex++ % 4 + 1);
        UGameplayStatics::PlaySoundAtLocation(Game->World, Game->Sounds[Name], FVector(Position, Floor + 12),
                                              (bWalking ? .45f : .72f)*ListenerGain);
    }
    int Level = FMath::RoundHalfToEven(Blend * 5);
    if (!Changed && Moved == 0 && OldHeading == Heading && OldLevel == Level && (bControlled || (Age > 0 && Phase > 0)))
        return;
    int Index = Level ? int(Phase) % Count : 0;
    Pose(Motion.Cycles[Level][Index],
         FTransform(FQuat(FVector::UpVector, Heading - UE_DOUBLE_PI / 2), FVector(Position, Floor + 1)));
}
