#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "OpeningBatch.generated.h"

// A single editable family of repeated architectural parts inside one room.
UCLASS()
class AOpeningBatch : public AActor
{
    GENERATED_BODY()
  public:
    AOpeningBatch()
    {
        Pieces = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pieces"));
        Pieces->SetMobility(EComponentMobility::Static);
        SetRootComponent(Pieces);
    }

    UPROPERTY(VisibleAnywhere, Category="Structure")
    TObjectPtr<UInstancedStaticMeshComponent> Pieces;
};
