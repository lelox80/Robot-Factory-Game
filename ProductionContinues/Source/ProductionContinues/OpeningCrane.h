#pragma once
#include "CoreMinimal.h"
#include "CollisionQueryParams.h"

class FFactoryGame;
class AStaticMeshActor;

// The drive owns the moving bindings. Passenger movement and controls stay with the level.
// All positions refer to the centre of the bottom face of the spreader, in world cm.
class FOpeningCrane
{
  public:
    bool Setup(FFactoryGame& Game);
    void Reset(bool Intake=false);
    void TakeOver();
    // Signed world-axis requests (-1..1), Grip is a press, not a held button.
    void Update(double Dt,FVector Input=FVector::ZeroVector,bool Grip=false);

    FVector Hook() const { return Position; }
    FVector Cab() const { return Deck + FVector(Position.X-Home.X,Position.Y-Home.Y,0); }
    FVector Velocity() const { return Speed; }
    FVector S4() const { return Cases.IsValidIndex(Gate)?Cases[Gate].Top:FVector::ZeroVector; }
    FVector TargetDelta() const { return Aim-Position; }
    FName Target() const { return Key(Candidate); }
    FName Load() const { return Key(Held); }
    bool Automatic() const { return Auto; }
    bool Aligning() const { return Centering; }
    bool Ready() const { return CanGrip; }
    bool Clear() const;
    bool Blocked() const { return Stops!=0; }
    uint8 BlockMask() const { return Stops; } // X=1, Y=2, Z=4
    int Transfers() const { return Deliveries; }

  private:
    enum class ERig : uint8 { Bridge, Cabin, Head, Rope };
    struct FPart
    {
        AStaticMeshActor* Body;
        FVector Origin;
        ERig Joint;
    };
    struct FCase
    {
        AStaticMeshActor* Body;
        FName Name;
        FVector Origin, Offset, Extent, Top;
        double Height() const { return 2.*Extent.Z; }
    };
    FFactoryGame* G=nullptr;
    TArray<FPart> Parts;
    TArray<FCase> Cases;
    FCollisionQueryParams CabinQuery, HookQuery;
    FVector Home=FVector::ZeroVector, Deck=FVector::ZeroVector;
    FBox Passage=FBox(ForceInit);
    FVector Pickup=FVector::ZeroVector;
    FVector Bays[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector Position=FVector::ZeroVector, Speed=FVector::ZeroVector, Aim=FVector::ZeroVector;
    FVector GripPoint=FVector::ZeroVector;
    double RopeTop=0;
    int Held=INDEX_NONE, Gate=INDEX_NONE, Candidate=INDEX_NONE, Deliveries=0;
    uint8 Stops=0;
    bool Auto=true, Centering=false, CanGrip=false, Releasing=false, VisitingEntrance=false;

    FName Key(int Index) const { return Cases.IsValidIndex(Index)?Cases[Index].Name:NAME_None; }
    void Pose(FVector Before,bool Force=false);
    bool Pass(FVector From,FVector To) const;
    bool FreeTop(int Index) const;
    bool DeckBelow(FVector& Contact) const;
    void FindTarget();
    void Clutch(int Index);
    FVector AutoGoal() const;
    void Drive(double Dt,FVector Request,bool Guided);
};
