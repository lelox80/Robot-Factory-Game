#include "Robot.h"

using namespace Factory;
const TArray<FBox2D> FRobot::Cover = {
    {{-700, -385}, {-604, 385}}, {{-395, 300}, {-117, 400}},   {{-413, -400}, {-187, -351}},
    {{-15, -400}, {91, -351}},   {{-186, -400}, {-168, -254}}, {{91, -10}, {157, 150}},
    {{132, -127}, {154, -65}},   {{-700, 400}, {-600, 420}},   {{-400, 400}, {500, 420}},
    {{-620, 400}, {-600, 1200}}, {{-400, 400}, {-380, 1200}},  {{-800, 1180}, {-600, 1200}},
    {{-400, 1180}, {100, 1200}}, {{-820, 1200}, {-800, 2000}}, {{100, 1200}, {120, 2000}},
    {{-800, 2000}, {100, 2020}}, {{-340, 1480}, {-100, 1720}}};
// Values beyond 1 mean that the whole segment is clear.
double FRobot::FirstBlock(FVector2D Start, FVector2D End, const TArray<FBox2D> &Boxes)
{
    double Nearest = 2;
    for (const auto &Box : Boxes)
    {
        double Low = 0, High = 1;
        for (int Axis = 0; Axis < 2; ++Axis)
        {
            double Delta = End[Axis] - Start[Axis];
            if (FMath::Abs(Delta) < 1e-6)
            {
                if (Start[Axis] < Box.Min[Axis] || Start[Axis] > Box.Max[Axis])
                    Low = 2;
            }
            else
            {
                double A = (Box.Min[Axis] - Start[Axis]) / Delta, B = (Box.Max[Axis] - Start[Axis]) / Delta;
                Low = FMath::Max(Low, FMath::Min(A, B));
                High = FMath::Min(High, FMath::Max(A, B));
            }
            if (Low > High)
                break;
        }
        if (Low <= High)
            Nearest = FMath::Min(Nearest, Low);
    }
    return Nearest;
}
namespace
{
const TArray<FVector2D> Patrol = {{-110, -170}, {-335, -160}, {-495, -70}, {-495, 180}, {-500, 520},
                                  {-500, 1290}, {-630, 1820}, {-8, 1850},  {-8, 1320},  {-500, 1290},
                                  {-500, 520},  {-495, 180},  {-265, 210}, {-73, 136},  {-205, 15}};
struct FWorkshopGraph
{
    TArray<FBox2D> Blocks;
    TArray<FVector2D> Nodes = {{28, -67},   {28, 207},    {-227, -213}, {-127, -213}, {-434, 260},
                               {-77, 260},  {-455, -305}, {-554, 1250}, {-444, 1250}, {-444, 244},
                               {-554, 244}, {-390, 1430}, {-50, 1430},  {-390, 1770}, {-50, 1770}};
    TArray<TArray<int>> Edges;
    bool Clear(FVector2D A, FVector2D B) const
    {
        return FRobot::FirstBlock(A, B, Blocks) > 1;
    }
    FWorkshopGraph()
    {
        for (auto Box : FRobot::Cover)
            Blocks.Add(Box.ExpandBy(36));
        Blocks.Emplace(FVector2D(32, -63), FVector2D(180, 203));
        Blocks.Emplace(FVector2D(105, -400), FVector2D(500, 400));
        for (auto Point : Patrol)
            Nodes.AddUnique(Point);
        Edges.SetNum(Nodes.Num());
        for (int i = 0; i < Nodes.Num(); ++i)
            for (int j = 0; j < i; ++j)
                if (Clear(Nodes[i], Nodes[j]))
                {
                    Edges[i].Add(j);
                    Edges[j].Add(i);
                }
    }
    // Dijkstra on the small static visibility graph. Retain the first corner of each path.
    FVector2D Waypoint(FVector2D Start, FVector2D Goal) const
    {
        struct FPath
        {
            double Cost = MAX_dbl;
            int First = -1;
            bool Done = false;
        };
        TArray<FPath, TInlineAllocator<32>> Paths;
        Paths.SetNum(Nodes.Num());
        for (int i = 0; i < Nodes.Num(); ++i)
        {
            double Distance = (Nodes[i] - Start).Size();
            if (Distance > 1 && Clear(Start, Nodes[i]))
                Paths[i] = {Distance, i, false};
        }
        double Best = MAX_dbl;
        FVector2D Result = Goal;
        while (true)
        {
            int Index = -1;
            double Cost = Best;
            for (int i = 0; i < Nodes.Num(); ++i)
                if (!Paths[i].Done && Paths[i].Cost < Cost)
                {
                    Index = i;
                    Cost = Paths[i].Cost;
                }
            if (Index < 0)
                return Result;
            Paths[Index].Done = true;
            double Total = Cost + (Nodes[Index] - Goal).Size();
            if (Total < Best && Clear(Nodes[Index], Goal))
            {
                Best = Total;
                Result = Nodes[Paths[Index].First];
            }
            for (int Next : Edges[Index])
            {
                double NewCost = Cost + (Nodes[Index] - Nodes[Next]).Size();
                if (NewCost < Paths[Next].Cost)
                    Paths[Next] = {NewCost, Paths[Index].First, false};
            }
        }
    }
};
} // namespace
void FRobot::Advance(double Dt, bool Concealed)
{
    static const FWorkshopGraph Graph;
    FVector2D Target(Game->Eye.X, Game->Eye.Y);
    auto Error = [&](FVector2D Point) {
        return Wrap(atan2(Point.Y - Position.Y, Point.X - Position.X) - Heading + UE_DOUBLE_PI, 2 * UE_DOUBLE_PI) -
               UE_DOUBLE_PI;
    };
    double Distance = (Position - Target).Size();
    bVisible = !Concealed && FMath::Abs(Error(Target)) < HalfFOV && FirstBlock(Position, Target, Cover) > 1;
    bHeard = !Concealed && Game->NoiseRadius > 0 && Distance <= Game->NoiseRadius;
    bCaught = bVisible && Distance <= 106;
    if (bVisible || bHeard)
    {
        RouteIndex = -1;
        Last = Target;
        Memory = bHeard && !bVisible ? 10 : 1.3;
    }
    else if (Concealed || (Memory -= Dt) <= 0)
        Last.Reset();

    bool Changed = bWalking != (!Last.IsSet());
    bWalking = !Last.IsSet();
    if (Changed)
        Phase = 0;
    const auto &Motion = bWalking ? Walk : Run;
    int Count = Motion.Cycles[0].Num();
    double Moved = 0, OldHeading = Heading;
    auto Approach = [&](FVector2D Point, double Travel, double Rate, double Threshold) {
        double Angle = Error(Point);
        Heading += FMath::Clamp(Angle, -Rate * Dt, Rate * Dt);
        if (FMath::Abs(Angle) >= Threshold || Travel <= 0)
            return;
        FVector2D End = Position + (Point - Position).GetSafeNormal() * Travel;
        if (Graph.Clear(Position, End))
        {
            Position = End;
            Moved = Travel;
        }
        else
            RouteIndex = -1;
    };
    if (Last)
    {
        FVector2D Dest = Last.GetValue();
        double Gap = (Position - Dest).Size();
        double Margin = bVisible ? 100 : 8;
        double Remaining = Gap - Margin;
        if (Remaining > 0 && !Graph.Clear(Position, Dest))
        {
            Dest = Graph.Waypoint(Position, Dest);
            Margin = 0;
        }
        Approach(Dest, FMath::Min3(Dt * 24 * Motion.Stride / Count, (Position - Dest).Size() - Margin, Remaining),
                 5, .75);
        if (!bVisible && Gap <= 8)
            Last.Reset();
    }
    else
    {
        if (RouteIndex < 0)
        {
            double Best = MAX_dbl;
            for (int i = 0; i < Patrol.Num(); ++i)
            {
                double Gap = (Position - Patrol[i]).Size();
                if (Gap < Best && Graph.Clear(Position, Patrol[i]))
                {
                    Best = Gap;
                    RouteIndex = i;
                }
            }
        }
        if (RouteIndex < 0)
            Heading += Dt * .68;
        else
        {
            FVector2D Dest = Patrol[RouteIndex];
            double Gap = (Position - Dest).Size();
            if (Gap < 5)
                RouteIndex = (RouteIndex + 1) % Patrol.Num();
            else
                Approach(Dest, FMath::Min(74 * Dt, Gap), 1.6, .32);
        }
    }
    int Before = int(Phase), OldLevel = FMath::RoundHalfToEven(Blend * 5);
    Phase += Moved * Count / Motion.Stride;
    Blend = FMath::Clamp(Blend + (Moved > 0 ? 6 : -6) * Dt, 0., 1.);
    for (int i = Before + 1; i <= int(Phase); ++i)
    {
        if (i % Count != (bWalking ? 7 : 5) && i % Count != (bWalking ? 21 : 15))
            continue;
        FName Name = Indexed(bWalking ? TEXT("Metall_Gehen_") : TEXT("Metall_Rennen_"), StepIndex++ % 4 + 1);
        UGameplayStatics::PlaySoundAtLocation(Game->World, Game->Sounds[Name], FVector(Position, 12),
                                              bWalking ? .45f : .72f);
    }
    int Level = FMath::RoundHalfToEven(Blend * 5);
    if (!Changed && Moved == 0 && OldHeading == Heading && OldLevel == Level && Age > 0 && Phase > 0)
        return;
    int Index = Level ? int(Phase) % Count : 0;
    Pose(Motion.Cycles[Level][Index],
         FTransform(FQuat(FVector::UpVector, Heading - UE_DOUBLE_PI / 2), FVector(Position, 1)));
}
