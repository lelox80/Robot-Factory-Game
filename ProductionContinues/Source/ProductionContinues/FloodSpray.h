#pragma once
#include "CoreMinimal.h"

class AActor;
class FFactoryGame;
class UMaterialInterface;
class UStaticMesh;

// Pool sheets use a repeating UV. Each small facet instead carries a single
// material sample (type and brightness) across all four corners.
struct FWaterQuad
{
    FVector Centre, U, V;
    FVector2f Sample{-1,-1};
};
UStaticMesh* BuildWaterMesh(UMaterialInterface* Material,TConstArrayView<FWaterQuad> Quads);

struct FFloodSpray
{
    void Setup(FFactoryGame& Game,UStaticMesh* Rings);
    void Tick(FFactoryGame& Game,double Time,bool Under,double Impact);
    void Reset();
    bool Active() const { return Strength>0.; }

private:
    TArray<AActor*> Silt, Drops;
    AActor* Crown=nullptr;
    AActor* Wake=nullptr;
    TWeakObjectPtr<class USpotLightComponent> Lamp;
    TWeakObjectPtr<class UMaterialInstanceDynamic> Grains;
    FVector Origin{}, Drift{};
    double Strength=0.,Start=0.;
    bool Visible=false, MeasureDrift=false;
};
