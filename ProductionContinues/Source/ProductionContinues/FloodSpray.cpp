#include "FloodSpray.h"
#include "FactoryGame.h"
#include "FloodHall.h"
#include "LabSurface.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

UStaticMesh* BuildWaterMesh(UMaterialInterface* Material,TConstArrayView<FWaterQuad> Quads)
{
    auto* Result=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    FMeshDescription Mesh;
    FStaticMeshAttributes Attr(Mesh);
    Attr.Register();
    Mesh.ReserveNewVertices(4*Quads.Num());
    Mesh.ReserveNewVertexInstances(4*Quads.Num());
    Mesh.ReserveNewTriangles(2*Quads.Num());
    auto UVs=Attr.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    auto Positions=Attr.GetVertexPositions();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    const auto Group=Mesh.CreatePolygonGroup();
    const FName Slot(TEXT("Current"));
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    Result->GetStaticMaterials().Emplace_GetRef(Material,Slot).UVChannelData=FMeshUVChannelInfo(120.f);
    for (const FWaterQuad& Q:Quads)
    {
        FVertexInstanceID Corner[4];
        int Index=0;
        const FVector3f Normal((Q.U^Q.V).GetSafeNormal());
        const FVector3f Tangent(Q.U.GetSafeNormal());
        for (FVector Point:{Q.Centre-Q.U-Q.V,Q.Centre-Q.U+Q.V,Q.Centre+Q.U+Q.V,Q.Centre+Q.U-Q.V})
        {
            const auto Node=Mesh.CreateVertex();
            Positions[Node]=FVector3f(Point);
            const auto I=Mesh.CreateVertexInstance(Node);
            Corner[Index++]=I;
            Normals[I]=Normal;
            Tangents[I]=Tangent;
            Signs[I]=1.f;
            FVector2f UV=Q.Sample.X<0?FVector2f(Point.X/120.,Point.Y/120.):Q.Sample;
            // Small glints on the rising edge, a darker trailing edge.
            if (UV.X>.5f && Q.Sample.X>0) UV.Y*=Index==2 || Index==3 ? 1.f : .24f;
            UVs.Set(I,0,UV);
        }
        FVertexInstanceID First[]={Corner[0],Corner[1],Corner[2]};
        FVertexInstanceID Last[]={Corner[0],Corner[2],Corner[3]};
        Mesh.CreateTriangle(Group,First);
        Mesh.CreateTriangle(Group,Last);
    }
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bMarkPackageDirty=false;
    Params.bCommitMeshDescription=false;
    if (Result->BuildFromMeshDescriptions({&Mesh},Params)) return Result;
    UE_LOG(LogTemp,Error,TEXT("Workshop water geometry failed"));
    return nullptr;
}

namespace
{
// Three independent currents. These are world positions even when swimming
// backwards, turning in place or looking along the wall of a submerged bore.
const FVector Mid((FFloodHall::StartX+FFloodHall::EndX)*.5,FFloodHall::CenterY,FFloodHall::WaterZ-280.);
FVector Radial(double Angle) { return {FMath::Cos(Angle),FMath::Sin(Angle),0}; }

void Animate(AActor* Batch,FVector Centre,double Width,double Height)
{
    if (!Batch) return;
    const bool Hidden=Height<=0.;
    if (!Hidden) Batch->SetActorTransform(FTransform(FQuat::Identity,Centre,FVector(Width,Width,Height)));
    if (Batch->IsHidden()!=Hidden) Batch->SetActorHiddenInGame(Hidden);
}
}

void FFloodSpray::Setup(FFactoryGame& Game,UStaticMesh* Rings)
{
    if (!FApp::CanEverRender()) return;
    Lamp=Game.Pawn->FindComponentByClass<USpotLightComponent>();
    auto* Finish=Game.Asset<UMaterialInterface>(TEXT("/Game/Lens/M_WaterFlecks"));
    auto Spawn=[&](UStaticMesh* Mesh)
    {
        auto* A=Lab::Mesh(Game,TEXT("/Engine/BasicShapes/Cube"),Mid,{});
        A->SetActorHiddenInGame(true);
        auto* C=A->GetStaticMeshComponent();
        C->SetStaticMesh(Mesh);
        C->SetTranslucentSortPriority(1);
        return C;
    };
    if (Rings) Wake=Spawn(Rings)->GetOwner();
    if (!Finish) return;
    FRandomStream Noise(31349);
    TArray<FWaterQuad> Quads;
    constexpr int Count=2450;
    Quads.Reserve(Count);
    for (int Layer=0;Layer<3;++Layer)
    {
        Quads.Reset();
        for (int I=0;I<Count;++I)
        {
            const FVector P(Noise.FRandRange(-1745,1745),Noise.FRandRange(-470,470),Noise.FRandRange(-268,268));
            const double Width=Noise.FRandRange(.34f,.78f)+.17*Layer;
            const FVector U=Radial(Noise.FRandRange(0,6.28f))*Width;
            const FVector V=FVector(-U.Y,U.X,Noise.FRandRange(-1,1))*.78;
            Quads.Add(FWaterQuad{P,U,V,{0,float(Noise.FRandRange(.08,1.))}});
        }
        auto* Mesh=BuildWaterMesh(Finish,Quads);
        if (!Mesh) return;
        auto* C=Spawn(Mesh);
        if (!Grains.IsValid()) Grains=C->CreateDynamicMaterialInstance(0);
        else C->SetMaterial(0,Grains.Get());
        Silt.Add(C->GetOwner());
    }

    // A broken sheet curls outwards. Three sprays leave it on separate arcs.
    // Batch the droplets by launch speed so only four transforms move in flight.
    Quads.Reset();
    for (int I=0;I<47;++I)
    {
        const FVector N=Radial(I*(UE_DOUBLE_PI*2./47.));
        const FVector Rise=N*Noise.FRandRange(4,16)+FVector(0,0,Noise.FRandRange(8,28));
        Quads.Add(FWaterQuad{N*76+Rise,FVector(-N.Y,N.X,0)*Noise.FRandRange(1.7f,6.f),
            Rise,{1,float(Noise.FRandRange(.05,.52))}});
    }
    if (auto* Mesh=BuildWaterMesh(Finish,Quads)) Crown=Spawn(Mesh)->GetOwner();
    for (int Layer=0;Layer<3;++Layer)
    {
        Quads.Reset();
        for (int I=0;I<48;++I)
        {
            const FVector N=Radial(Noise.FRandRange(0,6.28f));
            const FVector P=N*Noise.FRandRange(69,128)+FVector(0,0,Noise.FRandRange(-28,17));
            const FVector U=FVector(-N.Y,N.X,0)*Noise.FRandRange(.30f,1.08f);
            const FVector V=N*.53+FVector(0,0,Noise.FRandRange(.61f,2.7f));
            // Taper both ends of a drop instead of projecting a square.
            Quads.Add(FWaterQuad{P,(U-V)*.60,(U+V)*.60,{1,float(Noise.FRandRange(.11,.77))}});
        }
        if (auto* Mesh=BuildWaterMesh(Finish,Quads)) Drops.Add(Spawn(Mesh)->GetOwner());
    }
}

void FFloodSpray::Reset()
{
    Strength=0.;
    Visible=false;
    for (auto* A:Silt) A->SetActorHiddenInGame(true);
    for (auto* A:Drops) A->SetActorHiddenInGame(true);
    if (Wake) Wake->SetActorHiddenInGame(true);
    if (Crown) Crown->SetActorHiddenInGame(true);
}

void FFloodSpray::Tick(FFactoryGame& Game,double Time,bool Under,double Impact)
{
    if (Under!=Visible)
    {
        Visible=Under;
        for (auto* A:Silt) A->SetActorHiddenInGame(!Under);
    }
    if (Under && Grains.IsValid())
    {
        // Use the physical emitter after its wall test and hand lag. An
        // extinguished lamp leaves no residual glint on the next frame.
        const bool Lit=Lamp.IsValid() && Lamp->IsVisible();
        const FVector Grip=Lit?Lamp->GetComponentLocation()-Game.Camera->GetComponentLocation():FVector::ZeroVector;
        const FVector Aim=Lit?Lamp->GetForwardVector():FVector::ZeroVector;
        Grains->SetVectorParameterValue("Grip",FLinearColor(Grip.X,Grip.Y,Grip.Z));
        Grains->SetVectorParameterValue("Beam",FLinearColor(Aim.X,Aim.Y,Aim.Z));
        for (int I=0;I<Silt.Num();++I)
        {
            const double Phase=Time*(.27+.11*I)+I*2.;
            Silt[I]->SetActorLocation(Mid+FVector(24*FMath::Sin(Phase),11*FMath::Cos(.8*Phase),9*FMath::Sin(1.6*Phase)));
        }
    }
    if (Impact>0.)
    {
        Origin=Game.Pawn->GetActorLocation();
        Origin.Z=FFloodHall::WaterZ+1.6;
        Drift=FVector::ZeroVector;
        MeasureDrift=true;
        Start=Time;
        Strength=FMath::Clamp(Impact,0.,1.);
    }
    if (!Active()) return;
    const double Age=FMath::Max(Time-Start,0.);
    // The swim sweep bypasses CharacterMovement. Sample one horizontal step
    // at impact so the droplets inherit momentum, then leave them in flight
    // even if the player turns or brakes. Rings stay at the point of entry.
    if (MeasureDrift && Age>0.)
    {
        const FVector Delta=Game.Pawn->GetActorLocation()-Origin;
        Drift=(FVector(Delta.X,Delta.Y,0.)/Age).GetClampedToMaxSize(350.)*.61;
        MeasureDrift=false;
    }
    const double Size=.58+.42*Strength;
    const double T=Age/Size;
    const double Lift=FMath::Max(0.,1.-FMath::Square(T/.55-1.));
    Animate(Crown,Origin,.26+T*1.35,T<.53?Size*4.*T*(.53-T)/.28:0.);
    for (int I=0;I<Drops.Num();++I)
    {
        const double Z=Age*((480.-64.*I)*Size-490.*Age);
        const double Scale=Factory::Smooth(Z,0.,47.)*Size;
        Animate(Drops[I],Origin+Drift*Age+FVector(0,0,Z),.27+Age*(2.08+.48*I)*Size,Scale);
    }
    Animate(Wake,Origin,.34+(T*3.1-T*T*.89)*Size,Lift);
    if (T>=1.1) Strength=0.;
}
