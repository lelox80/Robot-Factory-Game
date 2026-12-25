#include "NightDust.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Math/RandomStream.h"

void Factory::InstallNightDust(UWorld* World)
{
    if (!World || World->GetNetMode() == NM_DedicatedServer)
        return;

    // The map stores the six bounds and the material. Movement uses game time in the vertex shader.
    // Keeping each batch on its anchor ties its lifetime to the level, including PIE and restarts.
    static const FName Tag(TEXT("NightDust"));
    int32 Batches = 0, Flakes = 0;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        AStaticMeshActor* Zone = *It;
        if (!Zone->ActorHasTag(Tag) || Zone->FindComponentByClass<UInstancedStaticMeshComponent>())
            continue;
        UStaticMeshComponent* Volume = Zone->GetStaticMeshComponent();
        if (!Volume || !Volume->GetStaticMesh() || !Volume->GetMaterial(0))
            continue;

        // Anchors are scaled one-metre cubes. Shrink the fill region to contain the shader drift.
        const FVector Metres = Volume->GetComponentScale().GetAbs();
        const FVector Radius = Metres * 50.0 - FVector(15.0);
        if (Radius.GetMin() <= 0.0)
            continue;
        const int32 Count = FMath::Clamp(FMath::RoundToInt(2.5 * Metres.X * Metres.Y * Metres.Z), 1, 420);
        const int32 Seed = static_cast<int32>(GetTypeHash(Zone->GetActorLocation()) | 1u);
        FRandomStream Random(Seed);
        TArray<FTransform> Transforms;
        Transforms.Reserve(Count);
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FVector Offset = Random.RandPointInBox(FBox(-Radius, Radius));
            const double Width = Random.FRandRange(.0025f, .0065f);
            const FVector Size = FVector(1., .72, .52) * Width;
            Transforms.Emplace(Random.VRand().Rotation(), Offset, Size);
        }

        UInstancedStaticMeshComponent* Batch = NewObject<UInstancedStaticMeshComponent>(Zone, NAME_None, RF_Transient);
        Batch->SetupAttachment(Volume);
        Batch->SetAbsolute(false, false, true);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCastShadow(false);
        Batch->SetStaticMesh(Volume->GetStaticMesh());
        Batch->SetMaterial(0, Volume->GetMaterial(0));
        Batch->InstancingRandomSeed = Seed;
        Batch->SetCullDistances(900, 950);
        Batch->AddInstances(Transforms, false, false, false);
        Batch->RegisterComponent();
        ++Batches;
        Flakes += Count;
    }
    if (Batches)
        UE_LOG(LogTemp, Display, TEXT("Interior dust installed: %d zones, %d motes"), Batches, Flakes);
}
