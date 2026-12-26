#include "MillDucts.h"
#include "Math/Box2D.h"

namespace MillDucts
{
    static bool IsDuct(const FMillItem& I)
    {
        return I.Kind==TEXT("DuctRun") || I.Kind==TEXT("Vent");
    }

    struct FEnvelope
    {
        FIntVector Lo,Hi;
        int32 Axis;

        explicit FEnvelope(const FMillItem& I)
            : Lo(I.X,I.Y,I.BaseZ()), Hi(I.Right(),I.Bottom(),I.Top()),
              Axis(I.Kind==TEXT("Vent") ? I.Turn%2 : I.Turn) {}

        bool Intersects(const FEnvelope& B) const
        {
            return Lo.X<B.Hi.X && B.Lo.X<Hi.X && Lo.Y<B.Hi.Y && B.Lo.Y<Hi.Y && Lo.Z<B.Hi.Z && B.Lo.Z<Hi.Z;
        }

        bool Contains(const FEnvelope& B) const
        {
            return Lo.X<=B.Lo.X && Lo.Y<=B.Lo.Y && Lo.Z<=B.Lo.Z &&
                   Hi.X>=B.Hi.X && Hi.Y>=B.Hi.Y && Hi.Z>=B.Hi.Z;
        }
    };

    bool Connected(const FMillPlan& Plan, const FMillItem& Vent)
    {
        if (Vent.Kind!=TEXT("Vent")) return false;
        const FEnvelope Bounds(Vent);
        for (const FMillItem& I : Plan.Items)
            if (I.Kind==TEXT("DuctRun") && Bounds.Intersects(FEnvelope(I))) return true;
        return false;
    }

    bool CutsWall(const FMillItem& Run, bool AlongY, int32 Line)
    {
        // Test the actual volume, including the end fitting of a run that turns
        // on the wall. A fitting merely touching a wall must leave it intact.
        return AlongY ? Run.X<Line && Line<Run.Right() : Run.Y<Line && Line<Run.Bottom();
    }

    FIntVector Snap(const FMillPlan& Plan, FIntVector Point, int32 Radius)
    {
        FIntVector Result=Point;
        int64 Best=MAX_int64;
        for (const FMillItem& I : Plan.Items)
        {
            if (!IsDuct(I)) continue;
            const FEnvelope E(I);
            FIntVector P(I.X+I.W/2,I.Y+I.D/2,I.BaseZ());
            if (E.Axis==2)
                P.Z=FMath::Clamp(Point.Z,P.Z,FMath::Max(P.Z,I.Top()-Size));
            else
            {
                const int32 Pad=I.Kind==TEXT("Vent") ? 0 : Half;
                const int32 Axis=E.Axis==1 ? 1 : 0;
                if (E.Hi[Axis]-E.Lo[Axis]>=2*Pad)
                    P[Axis]=FMath::Clamp(Point[Axis],E.Lo[Axis]+Pad,E.Hi[Axis]-Pad);
            }
            // In plan view the cursor starts on the storey, even for a raised vent.
            const int64 DX=int64(Point.X)-P.X, DY=int64(Point.Y)-P.Y, DZ=int64(Point.Z)-P.Z;
            if (FMath::Abs(DX)>Radius || FMath::Abs(DY)>Radius || (FMath::Abs(DZ)>Radius && Point.Z!=I.Z)) continue;
            const int64 Dist=DX*DX+DY*DY;
            if (Dist>int64(Radius)*Radius) continue;
            const int64 Score=Dist*1000000+FMath::Abs(DZ);
            if (Score<Best) { Best=Score; Result=P; }
        }
        return Result;
    }

    static FMillItem Segment(const FMillPlan& Plan, FIntVector A, FIntVector B)
    {
        FMillItem I;
        I.Kind=TEXT("DuctRun");
        I.Turn=A.Z!=B.Z ? 2 : A.Y!=B.Y ? 1 : 0;
        I.Name=I.Turn==2 ? TEXT("Duct riser") : TEXT("Air duct");
        I.X=FMath::Min(A.X,B.X)-Half;
        I.Y=FMath::Min(A.Y,B.Y)-Half;
        const int32 Sill=FMath::Min(A.Z,B.Z);
        I.Z=MIN_int32;
        for (int32 Floor : Plan.Floors) if (Floor<=Sill) I.Z=FMath::Max(Floor,I.Z);
        if (I.Z!=MIN_int32) I.Lift=Sill-I.Z;
        I.W=FMath::Abs(A.X-B.X)+Size;
        I.D=FMath::Abs(A.Y-B.Y)+Size;
        I.H=FMath::Abs(A.Z-B.Z)+Size;
        return I;
    }

    static bool CheckSpan(const FMillPlan& Plan,const FMillItem& I,bool& Reused,TFunctionRef<void(FIntRect)> Obstructed)
    {
        const FEnvelope Span(I);
        for (const auto& Other : Plan.Items)
        {
            if (Other.BaseZ()>=I.Top() || Other.Top()<=I.BaseZ() || Other.Kind==TEXT("Deck")) continue;
            if (Other.IsRoom() || Other.Kind==TEXT("Partition"))
            {
                if (Other.X>=I.Right()+10 || Other.Right()<=I.X-10 ||
                    Other.Y>=I.Bottom()+10 || Other.Bottom()<=I.Y-10) continue;
                if (Other.Polygon())
                {
                    // The builder currently cuts axis-aligned walls only.
                    const FBox2D Bounds(FVector2D(I.X-10,I.Y-10),FVector2D(I.Right()+10,I.Bottom()+10));
                    for (int32 K=0; K<Other.Sides(); ++K)
                    {
                        const auto A=Other.Corner(K), B=Other.Corner(K+1);
                        if (A.X!=B.X && A.Y!=B.Y &&
                            FMath::LineBoxIntersection2D(Bounds,FVector2D(A),FVector2D(B)))
                        {
                            Obstructed(FIntRect(A.ComponentMin(B),A.ComponentMax(B)));
                            return false;
                        }
                    }
                }
                // Cross walls at right angles instead of cutting a trench along them.
                if (I.Turn==2) continue;
                bool Blocked=false;
                auto Wall=[&](bool AlongY,int32 Line,int32 Lo,int32 Hi,int32)
                {
                    if ((I.Turn==1)!=AlongY || !CutsWall(I,AlongY,Line)) return;
                    const int32 L=FMath::Max(Lo,AlongY ? I.Y : I.X);
                    const int32 R=FMath::Min(Hi,AlongY ? I.Bottom() : I.Right());
                    if (R-L<=Size) return;
                    Blocked=true;
                    Obstructed(AlongY ? FIntRect(Line,Lo,Line,Hi) : FIntRect(Lo,Line,Hi,Line));
                };
                if (Other.IsRoom()) Other.Walls(Wall);
                else if (Other.D>Other.W) Wall(true,Other.X+Other.W/2,Other.Y,Other.Bottom(),0);
                else Wall(false,Other.Y+Other.D/2,Other.X,Other.Right(),0);
                if (Blocked) return false;
                continue;
            }
            if (IsDuct(Other))
            {
                if (FEnvelope(Other).Contains(Span)) Reused=true;
                continue;
            }
            FEnvelope Obstacle(Other);
            if (Other.IsOpening())
            {
                // Doors and windows persist as zero-thickness wall lines.
                Obstacle.Lo.X-=20; Obstacle.Lo.Y-=20;
                Obstacle.Hi.X+=20; Obstacle.Hi.Y+=20;
                if (Other.Kind==TEXT("Window")) Obstacle.Lo.Z+=100;
            }
            if (!Span.Intersects(Obstacle)) continue;
            Obstructed(FIntRect(Other.X,Other.Y,Other.Right(),Other.Bottom()));
            return false;
        }
        return true;
    }

    bool ClearSpan(const FMillPlan& Plan,const FMillItem& I)
    {
        bool Reused=false;
        return CheckSpan(Plan,I,Reused,[](FIntRect){});
    }

    bool Route(const FMillPlan& Plan, FIntVector Start, FIntVector End, TArray<FMillItem>& Runs, FString& Reason)
    {
        Runs.Reset();
        Reason.Reset();
        auto Reject=[&](const TCHAR* Why) { Reason=Why; return false; };
        if (Start==End) return Reject(TEXT("Choose a different duct endpoint."));
        for (const auto& P : {Start,End})
            if (P.X< -500000+Half || P.X>500000 || P.Y< -500000+Half || P.Y>500000 ||
                P.Z< -100000 || P.Z>100000-Size)
                return Reject(TEXT("Duct endpoint outside the building limits."));
        if (FMath::Abs(Start.X-End.X)>50000-Size || FMath::Abs(Start.Y-End.Y)>50000-Size ||
            FMath::Abs(Start.Z-End.Z)>50000-Size)
            return Reject(TEXT("Split this long route into shorter runs."));

        // Evaluate both orthogonal bends, with a rise at every possible joint.
        // Prefer an internal rise and fewer bends. Only try a bypass when all
        // direct paths are blocked, keeping the interactive preview bounded.
        TArray<FIntRect,TInlineAllocator<8>> Blockers;
        auto Obstructed=[&](FIntRect Bounds)
        {
            if (Blockers.Num()<8) Blockers.AddUnique(Bounds);
        };
        int32 Best=MAX_int32;
        auto TryPath=[&](TArray<FIntVector,TInlineAllocator<5>> Path)
        {
            TArray<FMillItem> Candidate;
            int32 Cost=0;
            for (int32 N=1;N<Path.Num();++N)
            {
                const FMillItem I=Segment(Plan,Path[N-1],Path[N]);
                if (I.Z==MIN_int32 || I.Lift>50000 || I.W>50000 || I.D>50000 || I.H>50000 ||
                    I.X< -500000 || I.X>500000 || I.Y< -500000 || I.Y>500000) return;
                const FEnvelope Span(I);
                bool Reused=false;
                if(!CheckSpan(Plan,I,Reused,Obstructed))return;
                if (!Reused)
                {
                    Cost+=80+Span.Hi[Span.Axis]-Span.Lo[Span.Axis]-Size;
                    if (I.Turn==2 && (N==1 || N==Path.Num()-1)) Cost+=100;
                    Candidate.Add(I);
                }
            }
            if (Cost<Best) { Runs=MoveTemp(Candidate); Best=Cost; }
        };

        auto Via=[&](FIntPoint A, FIntPoint B)
        {
            TArray<FIntVector,TInlineAllocator<5>> Path={Start};
            for (const auto& P : {A,B,FIntPoint(End.X,End.Y)})
            {
                const FIntVector Next(P.X,P.Y,Start.Z);
                if (Next!=Path.Last()) Path.Add(Next);
            }
            if (Start.Z==End.Z) { TryPath(Path); return; }
            for (int32 Joint=Path.Num()-1;Joint>=0;--Joint)
            {
                auto Raised=Path;
                const FIntVector P=Path[Joint];
                Raised.Insert(P,Joint+1);
                for (int32 J=Joint+1;J<Raised.Num();++J) Raised[J].Z=End.Z;
                TryPath(Raised);
            }
        };
        const FIntPoint Finish(End.X,End.Y);
        Via({End.X,Start.Y},Finish);
        if (Start.X!=End.X && Start.Y!=End.Y) Via({Start.X,End.Y},Finish);
        if (Start.Z!=End.Z && (Start.X==End.X || Start.Y==End.Y) &&
            FMath::Max(FMath::Abs(Start.X-End.X),FMath::Abs(Start.Y-End.Y))>=2*Size)
            Via({(Start.X+End.X)/2,(Start.Y+End.Y)/2},Finish);

        if (Best==MAX_int32)
        {
            // Reserve the fitting plus a 25 cm margin on each side of an obstacle.
            // Limit the search to one bypass per route. Longer paths can be drawn in stages.
            constexpr int32 Gap=Half+25;
            const int32 Count=Blockers.Num();
            for (int32 N=0;N<Count;++N)
            {
                const FIntRect O=Blockers[N];
                for (int32 X : {O.Min.X-Gap,O.Max.X+Gap}) Via({X,Start.Y},{X,End.Y});
                for (int32 Y : {O.Min.Y-Gap,O.Max.Y+Gap}) Via({Start.X,Y},{End.X,Y});
            }
        }
        if (Best==MAX_int32) return Reject(TEXT("No clear duct route. Check the storeys and obstacles, or add a bend in stages."));
        if (!Runs.Num()) return Reject(TEXT("This duct is already connected."));
        if (Runs.Num()+Plan.Items.Num()>10000) { Runs.Reset(); return Reject(TEXT("Too many objects for this route.")); }
        return true;
    }

    // Project one face onto its two tangent axes. Remove only covered pieces,
    // instead of voxelizing the duct: long straight spans still use four boxes.
    using FPanels=TArray<FIntRect,TInlineAllocator<8>>;
    static void ClipPanels(FPanels& Panels, FIntRect Hole)
    {
        for (int32 J=Panels.Num()-1; J>=0; --J)
        {
            const FIntRect P=Panels[J];
            const int32 L=FMath::Max(P.Min.X,Hole.Min.X), R=FMath::Min(P.Max.X,Hole.Max.X);
            const int32 B=FMath::Max(P.Min.Y,Hole.Min.Y), T=FMath::Min(P.Max.Y,Hole.Max.Y);
            if (L>=R || B>=T) continue;
            Panels.RemoveAtSwap(J,1,EAllowShrinking::No);
            if (P.Min.X<L) Panels.Emplace(P.Min.X,P.Min.Y,L,P.Max.Y);
            if (R<P.Max.X) Panels.Emplace(R,P.Min.Y,P.Max.X,P.Max.Y);
            if (P.Min.Y<B) Panels.Emplace(L,P.Min.Y,R,B);
            if (T<P.Max.Y) Panels.Emplace(L,T,R,P.Max.Y);
        }
    }

    static bool HasFace(const FEnvelope& E, int32 Axis)
    {
        // Horizontal terminal mouths remain open. At an elbow the perpendicular
        // run naturally supplies the outside wall. Risers use side entrances.
        return E.Axis==2 || E.Axis!=Axis;
    }
}

void AMillBuilding::BuildDucts()
{
    using namespace MillDucts;
    TArray<FEnvelope> Network;
    for (const FMillItem& I : Plan.Items)
        if (I.Kind==TEXT("DuctRun")) Network.Emplace(I);
    if (Network.IsEmpty()) return;
    for (const FMillItem& I : Plan.Items)
        if (Connected(Plan,I)) Network.Emplace(I);

    auto* Skin=Kit(TEXT("Panel"));
    auto* Tread=Kit(TEXT("Deck"));
    auto* Rib=Kit(TEXT("Frame"));
    constexpr double Thickness=8.;
    for (int32 N=0; N<Network.Num(); ++N)
    {
        const FEnvelope& E=Network[N];
        TArray<int32,TInlineAllocator<8>> Neighbours;
        for (int32 J=0; J<Network.Num(); ++J)
            if (J!=N && E.Intersects(Network[J])) Neighbours.Add(J);

        for (int32 Axis=0; Axis<3; ++Axis)
        {
            if (!HasFace(E,Axis)) continue;
            const int32 U=Axis==0 ? 1 : 0, V=Axis==2 ? 1 : 2;
            for (int32 Sign : {-1,1})
            {
                const int32 Plane=Sign<0 ? E.Lo[Axis] : E.Hi[Axis];
                FPanels Panels;
                Panels.Emplace(E.Lo[U],E.Lo[V],E.Hi[U],E.Hi[V]);
                bool Mouth=E.Axis==2 && Axis==0;
                for (int32 J : Neighbours)
                {
                    const FEnvelope& Other=Network[J];
                    if (Mouth && (Sign<0 ? Other.Lo.Z<=E.Lo.Z : Other.Hi.Z>=E.Hi.Z))
                        Mouth=false;
                    // If both runs share a face, only the first one owns its
                    // overlapping patch. Opposite faces inside the union disappear.
                    const int32 Cover=Sign<0 ? Plane-Other.Lo[Axis] : Other.Hi[Axis]-Plane;
                    if (Cover>0 || (Cover==0 && J<N && HasFace(Other,Axis)))
                        ClipPanels(Panels,FIntRect(Other.Lo[U],Other.Lo[V],Other.Hi[U],Other.Hi[V]));
                }
                if (Mouth)
                {
                    const int32 Z=Sign<0 ? E.Lo.Z : E.Hi.Z-Size;
                    ClipPanels(Panels,FIntRect(E.Lo.Y,Z,E.Hi.Y,Z+Size));
                }

                const bool Floor=Axis==2 && Sign<0;
                for (const FIntRect& P : Panels)
                {
                    FVector Centre=FVector::ZeroVector, Dimensions=FVector::ZeroVector;
                    Centre[Axis]=Plane-(Floor ? 1 : Sign)*Thickness*.5;
                    Centre[U]=P.Min.X+P.Width()*.5;
                    Centre[V]=P.Min.Y+P.Height()*.5;
                    Dimensions[Axis]=Thickness;
                    Dimensions[U]=P.Width();
                    Dimensions[V]=P.Height();
                    Block(Centre,Dimensions);
                    // The walking plane is exactly the sill. Offset only the
                    // visible floor to avoid z-fighting with a host room slab.
                    if (Floor) Centre.Z+=.3;
                    Mesh(Floor ? Tread : Skin,Centre,Dimensions,0,false);

                    if (Axis==2 || E.Axis==2 || P.Width()<40) continue;
                    const int32 Bays=FMath::Clamp(FMath::DivideAndRoundUp(P.Width(),175),1,24);
                    Dimensions[U]=4;
                    Dimensions[Axis]=3;
                    Centre[Axis]=Plane-Sign*Thickness;
                    for (int32 K=0; K<=Bays; ++K)
                    {
                        Centre[U]=P.Min.X+4.+(P.Width()-8.)*K/Bays;
                        Mesh(Rib,Centre,Dimensions,0,false);
                    }
                }
            }
        }
    }
}
