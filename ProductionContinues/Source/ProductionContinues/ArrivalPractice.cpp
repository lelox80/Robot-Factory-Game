#include "Arrival.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

// Temporary development fixtures in the empty apron next to the car.
// No station, equipment or lighting is added to the authored level.
namespace
{
const FVector Bay(-1350,880,0);
const FVector ConsoleOffset(410,0,0);
}

void FArrival::ClearPractice()
{
    PracticeTime=-1;
    Practice={};
    if (Fixtures.IsEmpty()) return;
    Field.Throwables.RemoveAll([this](const auto &Item){return Fixtures.Contains(Item.Name);});
    Field.Kits.RemoveAll([this](FName Name){return Fixtures.Contains(Name);});
    Station={};
    for (const auto &Pair : Fixtures)
    {
        UnbindFixture(Pair.Key);
        Pair.Value->Destroy();
    }
    Fixtures.Reset();
}

void FArrival::BuildPractice()
{
    auto Add=[&](FName Name,const FString &Path,FVector Position,FVector Scale=FVector::OneVector,bool Solid=false)
    {
        auto *Actor=World->SpawnActor<AStaticMeshActor>();
        auto *Mesh=Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Asset<UStaticMesh>(Path));
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        Actor->SetActorScale3D(Scale);
        Actor->SetActorLocation(Bay+Position);
        Actor->SetActorHiddenInGame(Solid);
        BindFixture(Name,Actor);
        Fixtures.Add(Name,Actor);
        return Actor;
    };
    const FString Cube=TEXT("/Engine/BasicShapes/Cube");
    auto Block=[&](FName Key,FVector Center,FVector Size){Add(Key,Cube,Center,Size/100.,true);};
    Add("TestRail",TEXT("/Game/Kits/ServiceAccess/Rail200"),{0,0,0});
    Block("RailFace",{0,0,53},{200,10,106});
    Add("TestDuct",TEXT("/Game/Kits/Sandbox/Duct88"),{-365,0,0});
    Block("DuctTop",{-365,0,130},{230,160,84});
    Block("DuctLeft",{-470,0,44},{18,160,88});
    Block("DuctRight",{-260,0,44},{18,160,88});
    Add("TestBase",TEXT("/Game/Kits/Sandbox/Pallet105"),{-710,0,0});
    Add("TestTop",TEXT("/Game/Kits/Sandbox/Pallet105"),{-710,0,105});
    Block("TestStack",{-710,0,105},{160,130,210});
    Add("TestPlate",TEXT("/Game/Kits/Sandbox/StrikePlate"),{0,550,0});
    Block("TestTarget",{0,543,155},{95,8,105});
    Add("TestSignal",Cube,{0,537,216},{.84,.06,.065});
    Show("TestSignal",Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Stop")));
    Add("TestBench",TEXT("/Game/Kits/Field/ToolCabinet"),{0,215,0});
    Block("TestCabinet",{0,215,38},{76,55,76});
    auto *Tin=Add("TestTin",TEXT("/Game/Kits/Field/Tin"),{0,215,83});
    Field.Throwables.Add({"TestTin",Tin->GetActorTransform(),6,1050});
    Add("TestKit",TEXT("/Game/Kits/Field/FirstAid"),{26,215,93});
    Field.Kits.Add("TestKit");

    Add("TestDesk",TEXT("/Game/Line/SM_Terminals"),ConsoleOffset);
    Add("TestGantry",TEXT("/Game/Line/SM_Gantry"),ConsoleOffset);
    Block("ConsoleBlock",ConsoleOffset+FVector(116,71,86),{90,178,172});
    Block("TestBelt",ConsoleOffset+FVector(200,0,48),{112,800,96});
    for (int32 i=0;i<9;++i)
        Add(Factory::Indexed(TEXT("Head"),i),TEXT("/Game/Line/SM_Carrier"),ConsoleOffset+FVector(200,-96+(i-4)*114,96));
    Add("Terminal",TEXT("/Game/Line/SM_Glass"),ConsoleOffset+FVector(91,28,145))->Tags.Add("LiveInspection");
    Add("Xray",TEXT("/Game/Line/SM_Glass"),ConsoleOffset+FVector(91,112,145));
    Add("Beam",Cube,ConsoleOffset+FVector(162,-96,130),{.01,.60,.01});
    Show("Beam",Asset<UMaterialInterface>(TEXT("/Game/Factory/M_Status")));
    Station.Setup(*this);
}

void FArrival::StartPractice(FName Command)
{
    bOpen=false;
    if (Command=="practiceTime")
    {
        if (!bLocked && !Hiding.bHidden) {PracticeTime=0; Practice={};}
        return;
    }
    Reset();
    BuildPractice();
    if (Command=="practiceDesk") Place(Bay+ConsoleOffset+FVector(-47,12,100),3);
    else if (Command=="practiceThrow")
    {
        Place(Bay+FVector(0,104,100),90);
        Player->SetControlRotation({-36,90,0});
    }
    else Place(Bay+FVector(0,-390,100),90);
    Action("torch");
}
