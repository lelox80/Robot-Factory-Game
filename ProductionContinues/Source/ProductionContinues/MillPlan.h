#pragma once
#include "CoreMinimal.h"
#include "FactoryBuilder.h"
#include "MillPlan.generated.h"

// All dimensions are integral centimetres. X right, Y down on plan. Z is finished floor.
// Room spans [Z,Z+H) including its top slab; underside is 20 cm below the next finished floor.
// Door/Gate/Window: one of W,D is zero on wall line, other is opening width, Z is storey base.
// Stair runs toward +X,+Y,-X,-Y for Turn 0..3. W,D are always world footprint incl landing.
// Deck, Shaft, Belt, Vent, Partition and catalogue props use a min corner and positive extents.
USTRUCT()
struct PRODUCTIONCONTINUES_API FMillItem
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() FString Kind;
    UPROPERTY() FString Name;
    UPROPERTY() int32 X=0;
    UPROPERTY() int32 Y=0;
    UPROPERTY() int32 Z=0;
    UPROPERTY() int32 W=0;
    UPROPERTY() int32 D=0;
    UPROPERTY() int32 H=0;
    UPROPERTY() int32 Turn=0;
    // The back of a mounted vent or ladder sits on its wall's plan line.
    // Turn points into the room. Lift is a vent sill relative to its storey.
    UPROPERTY() bool bMounted=false;
    UPROPERTY() int32 Lift=0;
    bool CanMount() const { return Kind==TEXT("Vent") || Kind==TEXT("Ladder"); }
    int32 BaseZ() const { return Z+Lift; }
    FMillItem WallFace() const
    {
        FMillItem Face=*this;
        if(Turn==2) Face.X+=W;
        if(Turn==3) Face.Y+=D;
        if(Turn%2) Face.D=0; else Face.W=0;
        Face.Z+=Lift;
        Face.Lift=0;
        Face.bMounted=false;
        return Face;
    }
    int32 Right() const { return X+W; }
    int32 Bottom() const { return Y+D; }
    int32 Top() const { return BaseZ()+H; }
    bool IsRoom() const { return Kind==TEXT("Room"); }
    bool IsOpening() const { return Kind==TEXT("Door") || Kind==TEXT("Gate") || Kind==TEXT("Window"); }
};

USTRUCT()
struct PRODUCTIONCONTINUES_API FMillPlan
{
    GENERATED_BODY()
    UPROPERTY() TArray<FMillItem> Items;
    UPROPERTY() TArray<int32> Floors = {0,400};
    UPROPERTY() int32 NextId=1;
    UPROPERTY() int32 Version=3;
    UPROPERTY() bool bRoofs=true;
    FMillItem* Find(int32 Id) {return Items.FindByPredicate([Id](const FMillItem& I){return I.Id==Id;});}
    const FMillItem* Find(int32 Id) const {return Items.FindByPredicate([Id](const FMillItem& I){return I.Id==Id;});}
};

UCLASS()
class PRODUCTIONCONTINUES_API AMillBuilding : public AFactoryAssembly
{
    GENERATED_BODY()
public:
    UPROPERTY() FMillPlan Plan;
private:
    void Build() override;
    void Furnish(const FMillItem& I);
};
