#include "LabSurface.h"
#include "FactoryGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void FLabParts::Init(FFactoryGame& Game,FVector Center,FRotator Facing)
{
    check(!Root);
    G=&Game;
    Root=G->World->SpawnActor<AActor>();
    if (G->Stations.Owner) Root->SetOwner(G->Stations.Owner);
    Root->Tags.Add("WorkshopSystemFixture");
    auto* Pivot=NewObject<USceneComponent>(Root,NAME_None,RF_Transient);
    Pivot->SetMobility(EComponentMobility::Movable);
    Root->SetRootComponent(Pivot);
    Pivot->RegisterComponent();
    Move(Center,Facing);
}

void FLabParts::Show(bool Visible)
{
    if (Root) Root->SetActorHiddenInGame(!Visible);
}

void FLabParts::Move(FVector CenterWorld,FRotator FacingWorld)
{
    if (Root) Root->SetActorLocationAndRotation(CenterWorld,FacingWorld);
}

FVector FLabParts::Location() const
{
    return Root->GetActorLocation();
}

void FLabParts::ResetPieces()
{
    for (auto& Group:Groups) Group.Pieces->ClearInstances();
    for (auto* Lens:Lenses) Lens->SetVisibility(false);
    LensCount=0;
}

UInstancedStaticMeshComponent* FLabParts::Batch(bool Round,FLinearColor Color)
{
    for (auto& Group:Groups)
        if (Group.Round==Round && Group.Color==Color) return Group.Pieces;
    auto* Pieces=NewObject<UInstancedStaticMeshComponent>(Root,NAME_None,RF_Transient);
    Pieces->SetupAttachment(Root->GetRootComponent());
    Pieces->SetMobility(EComponentMobility::Movable);
    Pieces->SetCanEverAffectNavigation(false);
    Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pieces->SetGenerateOverlapEvents(false);
    Pieces->SetCastShadow(false);
    Pieces->SetStaticMesh(G->Asset<UStaticMesh>(Round?TEXT("/Engine/BasicShapes/Cylinder"):TEXT("/Engine/BasicShapes/Cube")));
    auto* Finish=G->Asset<UMaterialInterface>(TEXT("/Game/Kits/Terminal/M_BenchEnamel"));
    if (Finish)
    {
        auto* Tint=UMaterialInstanceDynamic::Create(Finish,Pieces);
        Tint->SetVectorParameterValue("Color",Color);
        Finish=Tint;
    }
    Pieces->SetMaterial(0,Finish);
    Pieces->RegisterComponent();
    Groups.Add(FBatch{Color,Round,Pieces});
    return Pieces;
}

void FLabParts::Box(FVector Pos,FVector Size,FLinearColor Color,FRotator Rot)
{
    Batch(false,Color)->AddInstance(FTransform(Rot,Pos,Size/100.));
}

void FLabParts::Glow(FVector Pos,FVector Size,const TCHAR* Material,FRotator Rot)
{
    // The existing factory lamp materials only ship with standard mesh shaders.
    if (LensCount==Lenses.Num())
    {
        auto* Lens=NewObject<UStaticMeshComponent>(Root,NAME_None,RF_Transient);
        Lens->SetupAttachment(Root->GetRootComponent());
        Lens->SetMobility(EComponentMobility::Movable);
        Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Lens->SetCanEverAffectNavigation(false);
        Lens->SetCastShadow(false);
        Lens->SetStaticMesh(G->Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube")));
        Lens->RegisterComponent();
        Lenses.Add(Lens);
    }
    auto* Lens=Lenses[LensCount++];
    Lens->SetRelativeTransform(FTransform(Rot,Pos,Size/100.));
    Lens->SetMaterial(0,G->Asset<UMaterialInterface>(Material));
    Lens->SetVisibility(true);
}

void FLabParts::Disc(FVector Pos,double Radius,double Depth,FLinearColor Color,FRotator Rot)
{
    const FQuat Axis=Rot.Quaternion()*FQuat(FVector::RightVector,UE_DOUBLE_HALF_PI);
    Batch(true,Color)->AddInstance(FTransform(Axis,Pos,FVector(Radius*.02,Radius*.02,Depth*.01)));
}

void FLabParts::Rod(FVector A,FVector B,double Radius,FLinearColor Color)
{
    const double Length=(B-A).Size();
    if (Length<.001) return;
    const FQuat Axis=FRotationMatrix::MakeFromZ(B-A).ToQuat();
    Batch(true,Color)->AddInstance(FTransform(Axis,(A+B)*.5,FVector(Radius*.02,Radius*.02,Length*.01)));
}
