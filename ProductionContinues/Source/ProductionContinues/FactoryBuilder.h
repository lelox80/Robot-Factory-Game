#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactoryBuilder.generated.h"

class USplineComponent;
class UInstancedStaticMeshComponent;

UENUM(BlueprintType)
enum class EFactorySide : uint8
{
    Wall, Door, Gate, Window, Open
};

UENUM(BlueprintType)
enum class EFactoryProxyKind : uint8
{
    Box, Machine, Crate, Tank, Person
};

// Native construction components are serialized with a placed actor. Runtime needs no editor plugin.
UCLASS(Abstract, HideCategories=(Input,Replication,Networking,LOD,HLOD,DataLayers,Physics,Actor,Collision,Rendering,Tags,Cooking))
class PRODUCTIONCONTINUES_API AFactoryAssembly : public AActor
{
    GENERATED_BODY()
public:
    AFactoryAssembly();
    void OnConstruction(const FTransform& Transform) final override;

protected:
    virtual void Build() {}
    void Part(const TCHAR* Name, FVector Center, FVector Dimensions, float Yaw=0, bool Solid=true);
    void Block(FVector Center, FVector Dimensions, float Yaw=0);
    void Mesh(UStaticMesh* Source, FVector Center, FVector Dimensions, float Yaw, bool Solid, float Pitch=0);
    UStaticMesh* Kit(const TCHAR* Name);

    template<class T> T* Component()
    {
        // Use the engine's construction path so generated parts also survive map save and cooking.
        auto* C = CastChecked<T>(AddComponentByClass(T::StaticClass(), true, FTransform::Identity, true));
        C->SetMobility(EComponentMobility::Static);
        C->SetupAttachment(GetRootComponent());
        return C;
    }
private:
    // Only used while constructing, instances with the same mesh share one draw component.
    TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Batches;
};

UCLASS(DisplayName="Factory Room")
class PRODUCTIONCONTINUES_API AFactoryRoom : public AFactoryAssembly
{
    GENERATED_BODY()
public:
    /** Drag the far corner. Local +X is north, +Y east. The pivot stays at floor level in the south-west corner. */
    UPROPERTY(EditAnywhere, Category="Room", meta=(MakeEditWidget=true,Units="cm"))
    FVector Size = FVector(1200,1200,600);
    UPROPERTY(EditAnywhere, Category="Room")
    bool bCeiling = false;
    UPROPERTY(EditAnywhere, Category="Room")
    bool bLight = true;
    /** North wall at +X. */
    UPROPERTY(EditAnywhere, Category="Openings")
    EFactorySide North = EFactorySide::Wall;
    UPROPERTY(EditAnywhere, Category="Openings", meta=(Units="cm"))
    float NorthOffset = 0;
    /** East wall at +Y. */
    UPROPERTY(EditAnywhere, Category="Openings")
    EFactorySide East = EFactorySide::Wall;
    UPROPERTY(EditAnywhere, Category="Openings", meta=(Units="cm"))
    float EastOffset = 0;
    /** South wall at X = 0. */
    UPROPERTY(EditAnywhere, Category="Openings")
    EFactorySide South = EFactorySide::Wall;
    UPROPERTY(EditAnywhere, Category="Openings", meta=(Units="cm"))
    float SouthOffset = 0;
    /** West wall at Y = 0. */
    UPROPERTY(EditAnywhere, Category="Openings")
    EFactorySide West = EFactorySide::Wall;
    UPROPERTY(EditAnywhere, Category="Openings", meta=(Units="cm"))
    float WestOffset = 0;
private:
    void Build() override;
    void Side(EFactorySide Type, float& Offset, bool AlongY, double Fixed);
};

UCLASS(DisplayName="Factory Stair")
class PRODUCTIONCONTINUES_API AFactoryStair : public AFactoryAssembly
{
    GENERATED_BODY()
public:
    /** Foot at the pivot, climbs along local +X. Default 18 steps rise 324 cm in a 540 cm run. */
    UPROPERTY(EditAnywhere, Category="Stair", meta=(ClampMin="1", ClampMax="80"))
    int32 StepCount = 18;
    UPROPERTY(EditAnywhere, Category="Stair", meta=(ClampMin="100", ClampMax="600", Units="cm"))
    float Width = 200;
    UPROPERTY(EditAnywhere, Category="Stair", meta=(ClampMin="10", ClampMax="22", Units="cm"))
    float Rise = 18;
    UPROPERTY(EditAnywhere, Category="Stair", meta=(ClampMin="25", ClampMax="60", Units="cm"))
    float Tread = 30;
    UPROPERTY(EditAnywhere, Category="Stair")
    bool bRails = true;
    /** Add a level landing at the top. Disable if the stair meets an existing walkway. */
    UPROPERTY(EditAnywhere, Category="Stair")
    bool bLanding = true;
private:
    void Build() override;
};

UCLASS(DisplayName="Factory Walkway")
class PRODUCTIONCONTINUES_API AFactoryWalkway : public AFactoryAssembly
{
    GENERATED_BODY()
public:
    AFactoryWalkway();
    /** Drag or Alt-drag spline points to edit this level walkway. Use a stair to change elevation. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Path")
    TObjectPtr<USplineComponent> Path;
    UPROPERTY(EditAnywhere, Category="Walkway", meta=(ClampMin="100",ClampMax="600", Units="cm"))
    float Width = 200;
    UPROPERTY(EditAnywhere, Category="Walkway")
    bool bLeftRail = true;
    UPROPERTY(EditAnywhere, Category="Walkway")
    bool bRightRail = true;
    /** Set to zero for a suspended walkway. */
    UPROPERTY(EditAnywhere, Category="Walkway", meta=(ClampMin="0",ClampMax="3000",Units="cm"))
    float SupportHeight = 0;
private:
    void Build() override;
};

UCLASS(DisplayName="Factory Placeholder")
class PRODUCTIONCONTINUES_API AFactoryPlaceholder : public AFactoryAssembly
{
    GENERATED_BODY()
public:
    /** Stable request ID. A duplicate receives a fresh ID. */
    UPROPERTY(EditAnywhere,Category="Request")
    FString AssetId;
    UPROPERTY(EditAnywhere,Category="Request", meta=(MultiLine=true))
    FString DesignNotes;
    UPROPERTY(EditAnywhere,Category="Request")
    EFactoryProxyKind Kind = EFactoryProxyKind::Box;
    /** Footprint X/Y and height. Pivot is at the base, front faces local +X. */
    UPROPERTY(EditAnywhere,Category="Request",meta=(MakeEditWidget=true,Units="cm"))
    FVector Size = FVector(300,200,250);
    UPROPERTY(EditAnywhere,Category="Request")
    bool bSolid = true;
    /** Optional visual replacement. Clear it to recover the blockout without losing notes. */
    UPROPERTY(EditAnywhere,Category="Request")
    TObjectPtr<UStaticMesh> Replacement;
    UPROPERTY(EditAnywhere,Category="Request",meta=(EditCondition="Replacement != nullptr"))
    bool bFitToSize = true;
#if WITH_EDITOR
    void PostEditImport() override;
    void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;
#endif
private:
    void Build() override;
};
