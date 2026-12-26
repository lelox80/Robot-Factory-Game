#include "MillPlan.h"
#include "Components/PointLightComponent.h"

namespace MillGeometry
{
    constexpr int32 Slab = 20;
    constexpr int32 Wall = 10; // Each room owns its inner half of a shared wall.
    constexpr int32 Landing = 150;

    static FIntRect Footprint(const FMillItem& I)
    {
        return FIntRect(I.X,I.Y,I.Right(),I.Bottom());
    }

    // Half-open rectangles in XY for slabs and (distance along wall, Z) for walls.
    // Split only intersected solids. A large uncut surface needs just one collision box.
    static void Subtract(TArray<FIntRect>& Parts, const FIntRect& Hole, TArray<FIntRect>* Removed=nullptr)
    {
        for (int32 Index=Parts.Num()-1; Index>=0; --Index)
        {
            const FIntRect R=Parts[Index];
            const int32 L=FMath::Max(R.Min.X,Hole.Min.X), Rgt=FMath::Min(R.Max.X,Hole.Max.X);
            const int32 B=FMath::Max(R.Min.Y,Hole.Min.Y), T=FMath::Min(R.Max.Y,Hole.Max.Y);
            if (L>=Rgt || B>=T) continue;
            Parts.RemoveAtSwap(Index,1,EAllowShrinking::No);
            if (Removed) Removed->Emplace(L,B,Rgt,T);
            if (R.Min.X<L) Parts.Emplace(R.Min.X,R.Min.Y,L,R.Max.Y);
            if (Rgt<R.Max.X) Parts.Emplace(Rgt,R.Min.Y,R.Max.X,R.Max.Y);
            if (R.Min.Y<B) Parts.Emplace(L,R.Min.Y,Rgt,B);
            if (T<R.Max.Y) Parts.Emplace(L,T,Rgt,R.Max.Y);
        }
    }
}

void AMillBuilding::Build()
{
    using namespace MillGeometry;
    auto* FloorTile=Kit(TEXT("Floor"));
    auto* DeckTile=Kit(TEXT("Deck"));
    auto* WallTile=Kit(TEXT("Wall"));
    auto* FrameTile=Kit(TEXT("Frame"));
    auto* BeamTile=Kit(TEXT("Beam"));
    auto* StepTile=Kit(TEXT("Step"));

    TArray<const FMillItem*> Rooms, Decks, Stairs, Cuts, Openings;
    for (const FMillItem& I : Plan.Items)
    {
        if (I.IsOpening()) Openings.Add(&I);
        else if (I.IsRoom()) Rooms.Add(&I);
        else if (I.Kind==TEXT("Deck")) Decks.Add(&I);
        else if (I.Kind==TEXT("Shaft")) Cuts.Add(&I);
        else if (I.Kind==TEXT("Stair"))
        {
            if ((I.Turn%2 ? I.D : I.W)<=Landing || I.H<=0) continue;
            Stairs.Add(&I);
            Cuts.Add(&I);
        }
        else if (I.Kind==TEXT("Partition"))
        {
            const bool AlongY=I.D>I.W;
            Part(TEXT("Wall"),FVector(I.X+I.W*.5,I.Y+I.D*.5,I.Z+I.H*.5),
                FVector(FMath::Max(I.W,I.D),FMath::Min(I.W,I.D),I.H),AlongY ? 90 : 0);
        }
        else if (I.Kind!=TEXT("Start")) Furnish(I);
    }

    // A landing owns its space inside the stair cut. Decks take precedence over floors,
    // then ceilings fill only the uncovered area, including partially stacked rooms.
    TMap<int32,TArray<FIntRect>> Covered;
    auto Surface=[&](const FIntRect& Area, int32 Z, UStaticMesh* Tile, bool IsLanding=false)
    {
        TArray<FIntRect> Parts={Area};
        for (const FMillItem* Cut : Cuts)
            if (Cut->Z<Z && Z<=Cut->Top() && !(IsLanding && Cut->Kind==TEXT("Stair")))
                Subtract(Parts,Footprint(*Cut));
        auto& Occupied=Covered.FindOrAdd(Z);
        for (const FIntRect& Existing : Occupied) Subtract(Parts,Existing);
        Occupied.Add(Area);
        for (const FIntRect& R : Parts)
        {
            const double Height=Z-Slab*.5;
            Block(FVector(R.Min.X+R.Width()*.5,R.Min.Y+R.Height()*.5,Height),
                  FVector(R.Width(),R.Height(),Slab));
            for (int32 X=R.Min.X; X<R.Max.X; X+=200)
                for (int32 Y=R.Min.Y; Y<R.Max.Y; Y+=200)
                {
                    const double W=FMath::Min(200,R.Max.X-X), D=FMath::Min(200,R.Max.Y-Y);
                    Mesh(Tile,FVector(X+W*.5,Y+D*.5,Height),FVector(W,D,Slab),0,false);
                }
        }
    };

    for (const FMillItem* Stair : Stairs)
    {
        const FMillItem& I=*Stair;
        const bool AlongY=I.Turn%2!=0;
        const double Width=AlongY ? I.W : I.D;
        const double Run=(AlongY ? I.D : I.W)-Landing;
        const float Yaw=90.f*I.Turn;
        const FVector Forward=FRotator(0,Yaw,0).Vector();
        const FVector Side=FVector::UpVector ^ Forward;
        const FVector Foot=FVector(I.X+I.W*.5,I.Y+I.D*.5,I.Z)-Forward*((Run+Landing)*.5);
        auto At=[&](double X,double Y,double Z){return Foot+Forward*X+Side*Y+FVector(0,0,Z);};

        const int32 Count=FMath::DivideAndRoundUp(I.H,17);
        const double Tread=Run/Count, Rise=double(I.H)/Count;
        for (int32 N=0; N<Count; ++N)
            Mesh(StepTile,At((N+.5)*Tread,0,(N+.5)*Rise),FVector(Tread,Width,Rise),Yaw,true);

        FIntRect Pad=Footprint(I);
        switch (I.Turn)
        {
            case 0: Pad.Min.X=Pad.Max.X-Landing; break;
            case 1: Pad.Min.Y=Pad.Max.Y-Landing; break;
            case 2: Pad.Max.X=Pad.Min.X+Landing; break;
            case 3: Pad.Max.Y=Pad.Min.Y+Landing; break;
        }
        Surface(Pad,I.Top(),DeckTile,true);

        // Keep both sides of the landing open for a turn onto a deck or upper floor.
        if (Width<120) continue;
        const double Length=FMath::Sqrt(Run*Run+double(I.H)*I.H);
        const float Pitch=FMath::RadiansToDegrees(FMath::Atan2(double(I.H),Run));
        for (double Y : {5-Width*.5,Width*.5-5})
        {
            for (double H : {0.,48.,96.})
                Mesh(BeamTile,At(Run*.5,Y,I.H*.5+H),FVector(Length,8,8),Yaw,false,Pitch);
            for (int32 N=0; N<=Count; ++N)
            {
                if (N%3==0 || N==Count)
                    Mesh(FrameTile,At(N*Tread,Y,N*Rise+48),FVector(7,7,96),Yaw,false);
                if (N<Count)
                    Block(At((N+.5)*Tread,Y,(N+.5)*Rise+48),FVector(Tread,10,96+Rise),Yaw);
            }
        }
    }

    for (const FMillItem* Deck : Decks)
    {
        const FMillItem& I=*Deck;
        Surface(Footprint(I),I.Z,DeckTile);
        // Guard only exposed long edges. Leave ends and all connections accessible.
        const bool AlongY=I.D>I.W;
        const int32 A=AlongY ? I.Y : I.X, B=AlongY ? I.Bottom() : I.Right();
        const int32 L=AlongY ? I.X : I.Y, R=AlongY ? I.Right() : I.Bottom();
        if (R-L<120) continue;
        for (int32 Edge : {L,R})
        {
            TArray<FIntRect> Segments={FIntRect(A,0,B,1)};
            for (const FMillItem& Other : Plan.Items)
            {
                if (&I==&Other) continue;
                const bool Floor=Other.IsRoom() && (Other.Z==I.Z || (Plan.bRoofs && Other.Top()==I.Z));
                const bool Walkway=Other.Kind==TEXT("Deck") && Other.Z==I.Z;
                const bool Cut=(Other.Kind==TEXT("Stair") || Other.Kind==TEXT("Shaft")) &&
                               Other.Z<=I.Z && I.Z<=Other.Top();
                const bool Opening=Other.IsOpening() && Other.Z==I.Z;
                if (!Floor && !Walkway && !Cut && !Opening) continue;
                if ((AlongY ? Other.X : Other.Y)>Edge+10 || (AlongY ? Other.Right() : Other.Bottom())<Edge-10)
                    continue;
                Subtract(Segments,FIntRect((AlongY ? Other.Y : Other.X)-10,0,
                                          (AlongY ? Other.Bottom() : Other.Right())+10,1));
            }
            for (const FIntRect& S : Segments)
            {
                if (S.Width()<50) continue;
                const double Mid=S.Min.X+S.Width()*.5, Across=Edge+(Edge==L ? 5 : -5);
                Part(TEXT("Rail"),FVector(AlongY ? Across : Mid,AlongY ? Mid : Across,I.Z+48),
                     FVector(S.Width(),10,96),AlongY ? 90 : 0);
            }
        }
    }

    for (const FMillItem* Room : Rooms)
    {
        const FMillItem& I=*Room;
        Surface(Footprint(I),I.Z,FloorTile);
        auto Side=[&](bool AlongY, int32 Line, int32 Inward)
        {
            const int32 A=AlongY ? I.Y : I.X+Wall, B=AlongY ? I.Bottom() : I.Right()-Wall;
            const int32 Top=I.Top()-Slab;
            if (B<=A || Top<=I.Z) return;
            const double Fixed=Line+Inward*Wall*.5;
            const float Yaw=AlongY ? 90 : 0;
            auto At=[&](double U,double Z){return AlongY ? FVector(Fixed,U,Z) : FVector(U,Fixed,Z);};
            TArray<FIntRect> Parts={FIntRect(A,I.Z,B,Top)}, Trim;
            // A deck ends exactly at the shared wall centre. Let its slab own the
            // last ten centimetres too, so no wall box overlaps the walking surface.
            for (const FMillItem* D : Decks)
            {
                if (D->Z<=I.Z || D->Z>Top) continue;
                const int32 Lo=AlongY ? D->X : D->Y, Hi=AlongY ? D->Right() : D->Bottom();
                if (Lo>Fixed-Wall*.5 || Hi<Fixed+Wall*.5) continue;
                Subtract(Parts,FIntRect(AlongY ? D->Y : D->X,D->Z-Slab,
                                        AlongY ? D->Bottom() : D->Right(),D->Z));
            }
            // Both sides use the plan line, so a single opening also cuts a taller
            // neighbour or multiple rooms meeting at a junction.
            for (const FMillItem* O : Openings)
            {
                if (AlongY ? (O->W!=0 || O->X!=Line) : (O->D!=0 || O->Y!=Line)) continue;
                const int32 Left=AlongY ? O->Y : O->X, Right=AlongY ? O->Bottom() : O->Right();
                const int32 Sill=O->Z+(O->Kind==TEXT("Window") ? 100 : 0);
                if (Right<=A || Left>=B || Sill>=Top || O->Top()<=I.Z || Sill>=O->Top()) continue;
                Subtract(Parts,FIntRect(Left,Sill,Right,O->Top()));
                Trim.Emplace(Left-12,Sill-12,Right+12,O->Top()+12);
            }
            for (const FIntRect& P : Parts)
                Block(At(P.Min.X+P.Width()*.5,P.Min.Y+P.Height()*.5),FVector(P.Width(),Wall,P.Height()),Yaw);

            // Carve the frame out of the remaining mesh only, never across a second opening.
            TArray<FIntRect> Frames;
            for (const FIntRect& Border : Trim) Subtract(Parts,Border,&Frames);
            for (const FIntRect& F : Frames)
                Mesh(F.Width()>F.Height() ? BeamTile : FrameTile,
                     At(F.Min.X+F.Width()*.5,F.Min.Y+F.Height()*.5),FVector(F.Width(),Wall,F.Height()),Yaw,false);
            for (const FIntRect& P : Parts)
            {
                const int32 Rows=FMath::Max(1,FMath::RoundToInt(P.Height()/300.));
                const double H=double(P.Height())/Rows;
                for (int32 N=0; N<Rows; ++N)
                    for (int32 U=P.Min.X; U<P.Max.X; U+=200)
                    {
                        const double W=FMath::Min(200,P.Max.X-U);
                        Mesh(WallTile,At(U+W*.5,P.Min.Y+(N+.5)*H),FVector(W,Wall,H),Yaw,false);
                    }
            }
        };
        Side(true,I.X,1);
        Side(true,I.Right(),-1);
        Side(false,I.Y,1);
        Side(false,I.Bottom(),-1);

        const int32 Lights=FMath::Max(1,FMath::DivideAndRoundUp(I.H,800));
        for (int32 N=0; N<Lights; ++N)
        {
            auto* Light=Component<UPointLightComponent>();
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(FVector(I.X+I.W*.5,I.Y+I.D*.5,I.Z+(N+.75)*I.H/Lights));
            Light->SetCastShadows(false);
            Light->bUseInverseSquaredFalloff=false;
            Light->SetLightFalloffExponent(2);
            Light->SetAttenuationRadius(FMath::Max(850.,FVector2D(I.W,I.D).Size()));
            Light->SetIntensity(2.f);
            Light->SetLightColor(FLinearColor(1.f,.96f,.86f));
            Light->RegisterComponent();
        }
    }
    if (Plan.bRoofs)
        for (const FMillItem* Room : Rooms) Surface(Footprint(*Room),Room->Top(),FloorTile);
}
