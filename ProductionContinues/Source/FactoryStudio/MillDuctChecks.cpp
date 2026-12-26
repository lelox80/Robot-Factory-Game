#include "MillDucts.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "JsonObjectConverter.h"

bool RunMillDuctChecks(UWorld* World)
{
    int32 Count=0, Failed=0;
    auto Expect=[&](bool Ok,const TCHAR* What)
    {
        ++Count;
        if (!Ok)
        {
            ++Failed;
            UE_LOG(LogTemp,Error,TEXT("MillDuctChecks failed: %s"),What);
        }
    };
    FMillPlan Plan;
    FString Why;
    TArray<FMillItem> Runs;
    auto Add=[&](const TCHAR* Kind,int32 X,int32 Y,int32 Z,int32 W,int32 D,int32 H) -> FMillItem&
    {
        FMillItem& I=Plan.Items.AddDefaulted_GetRef();
        I.Kind=I.Name=Kind; I.Id=Plan.NextId++;
        I.X=X; I.Y=Y; I.Z=Z; I.W=W; I.D=D; I.H=H;
        return I;
    };
    auto Draw=[&](FIntVector A,FIntVector B)
    {
        if (!MillDucts::Route(Plan,A,B,Runs,Why)) return false;
        for (auto& I : Runs) { I.Id=Plan.NextId++; Plan.Items.Add(I); }
        return true;
    };
    const FIntVector A(200,300,0), B(1600,300,0);
    Expect(!Draw(A,A) && !Why.IsEmpty() && Runs.IsEmpty(),TEXT("Reject a zero-length route without adding geometry"));
    Expect(!Draw({0,0,-300},B) && Runs.IsEmpty(),TEXT("A route below the lowest storey needs another level"));
    Expect(Draw(A,{1600,900,0}) && Runs.Num()==2,TEXT("A diagonal gesture creates an orthogonal elbow"));
    Plan=FMillPlan();
    Add(TEXT("Press"),700,200,0,200,200,350);
    Expect(Draw(A,B) && Runs.Num()==3 && Runs[1].Bottom()<=200,TEXT("Bypass a machine with two turns"));
    Expect(!Draw(A,{800,300,0}) && Runs.IsEmpty(),TEXT("An occupied endpoint prevents a partial route"));
    Plan=FMillPlan();
    Add(TEXT("Partition"),0,290,0,1800,20,380);
    Expect(Draw(A,B) && Runs.Num()==3 && !MillDucts::CutsWall(Runs[1],false,300),
           TEXT("Bypass a parallel wall instead of carving a long slot"));
    Plan=FMillPlan();
    Add(TEXT("Room"),0,0,0,1000,1000,400).Outline={{0,0},{1000,0},{1000,1000}};
    Expect(!Draw(A,{500,500,0}) && Runs.IsEmpty(),TEXT("Never bury an endpoint in an uncut diagonal wall"));
    Plan=FMillPlan();
    Expect(Draw(A,{1600,300,400}) && Runs.Num()==3 && Runs[1].Turn==2 && Runs[1].H==550 &&
           Runs[2].Z==400,TEXT("An automatic rise between horizontal stretches includes both elbows"));
    Expect(MillDucts::Snap(Plan,{905,320,215})==FIntVector(900,300,215),TEXT("A riser can branch between floors"));

    Plan=FMillPlan();
    Add(TEXT("Room"),0,0,0,1000,1500,400);
    Add(TEXT("Room"),1000,0,0,1000,1500,400);
    Add(TEXT("Room"),0,0,400,2000,1500,400);
    Add(TEXT("Partition"),400,790,0,500,20,380);
    auto& Vent=Add(TEXT("Vent"),1000,1025,0,400,150,150);
    Vent.bMounted=true; Vent.Lift=120;
    const int32 VentId=Vent.Id;
    const auto Tap=MillDucts::Snap(Plan,{1200,1080,0});
    Expect(Tap==FIntVector(1200,1100,120),TEXT("Snap to the actual sill of a mounted vent"));
    Expect(Draw(Tap,{1200,1350,120}) && Runs[0].Lift==120 && MillDucts::Connected(Plan,*Plan.Find(VentId)),
           TEXT("Connect to a mounted vent without changing the original"));
    Expect(Draw(A,B) && Runs.Num()==1,TEXT("A straight route crosses a shared wall"));
    Expect(!Draw(B,A) && Runs.IsEmpty(),TEXT("Reject a covered run in either direction"));
    const auto Branch=MillDucts::Snap(Plan,{700,350,0});
    Expect(Branch==FIntVector(700,300,0) && Draw(Branch,{700,1200,0}),TEXT("Branch from the middle of a duct"));
    Expect(Draw(B,{1600,1200,0}),TEXT("Extend from the end of the network"));
    Expect(Draw({1600,800,0},{1600,800,400}) && Draw({1600,800,400},{1200,800,400}),
           TEXT("Connect a riser to another level"));
    Expect(Draw({300,1150,400},{300,1150,0}),TEXT("Place standalone descending riser"));
    FString Json;
    FMillPlan Reloaded;
    Expect(FJsonObjectConverter::UStructToJsonObjectString(Plan,Json) &&
           FJsonObjectConverter::JsonObjectStringToUStruct(Json,&Reloaded,0,0,true) &&
           FMillPlan::StaticStruct()->CompareScriptStruct(&Plan,&Reloaded,0),TEXT("Network JSON round trip"));

    auto Probe=[&](bool Sealed)
    {
        FActorSpawnParameters Params;
        Params.ObjectFlags=RF_Transient;
        Params.bDeferConstruction=true;
        Params.bCreateActorPackage=false;
        Params.bTemporaryEditorActor=true;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector Origin(52000,0,0);
        auto* Building=World ? World->SpawnActor<AMillBuilding>(Origin,FRotator::ZeroRotator,Params) : nullptr;
        Expect(Building!=nullptr,TEXT("Spawn transient duct collision fixture"));
        if (!Building) return;
        Building->Plan=Plan;
        Building->FinishSpawning(FTransform(Origin));
        TArray<UBoxComponent*> Boxes;
        Building->GetComponents(Boxes);
        auto Solid=[&](int32 X,int32 Y,int32 Z)
        {
            const FVector P=Origin+FVector(X,Y,Z);
            for (const auto* Box : Boxes)
            {
                if (!Box->IsRegistered() || !Box->IsQueryCollisionEnabled() ||
                    Box->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) continue;
                const auto Local=Box->GetComponentTransform().InverseTransformPosition(P).GetAbs();
                const auto Extent=Box->GetUnscaledBoxExtent();
                if (Local.X<Extent.X && Local.Y<Extent.Y && Local.Z<Extent.Z) return true;
            }
            return false;
        };
        if (Sealed)
        {
            Expect(Solid(995,300,75) && Solid(1005,300,75) && Solid(700,800,75) && Solid(1600,800,390),
                   TEXT("Removing runs restores shared wall, partition and slab"));
            Expect(Solid(1200,1170,195) && !Solid(995,1100,195),TEXT("Legacy mounted vent retains its original opening"));
        }
        else
        {
            Expect(!Solid(995,300,75) && !Solid(1005,300,75) && Solid(995,200,75) && Solid(1005,300,200),
                   TEXT("A duct cuts only its passage through both wall halves"));
            Expect(!Solid(700,800,75) && Solid(600,800,75),TEXT("Partition opening is bounded"));
            Expect(!Solid(700,370,75) && !Solid(630,300,75) && !Solid(770,300,75) && Solid(700,230,75),
                   TEXT("All three paths through a tee are open and the opposite panel is solid"));
            Expect(!Solid(1530,300,75) && !Solid(1600,370,75) && Solid(1670,300,75) && Solid(1600,230,75),
                   TEXT("A bend has no internal panels and two solid outside faces"));
            Expect(!Solid(1200,1170,195) && !Solid(1130,1100,195) && Solid(1200,1030,195),
                   TEXT("A branch also removes the old vent's side collision"));
            Expect(!Solid(1600,800,146) && !Solid(1600,800,390) && !Solid(1600,800,395) &&
                   !Solid(1530,800,475) && Solid(1700,800,390) && Solid(1600,800,545),
                   TEXT("Riser clears lower ceiling, floor slab and upper elbow"));
            Expect(!Solid(230,1150,75) && !Solid(370,1150,475) && Solid(230,1150,250) &&
                   Solid(300,1150,545),TEXT("Free riser ends have side access and retain their roof"));
            Expect(!Solid(130,300,75) && !Solid(1600,1270,75) && Solid(500,370,75) && Solid(500,300,146),
                   TEXT("Terminal mouths remain open while the sides and top block"));
        }
        Expect(World->DestroyActor(Building,false,false),TEXT("Clean up transient duct fixture"));
    };
    Probe(false);
    Plan.Items.RemoveAll([](const FMillItem& I){ return I.Kind==TEXT("DuctRun"); });
    Probe(true);
    UE_LOG(LogTemp,Display,TEXT("MillDuctChecks %s (%d checks, %d failed)"),Failed ? TEXT("FAILED") : TEXT("PASSED"),Count,Failed);
    return Failed==0;
}
