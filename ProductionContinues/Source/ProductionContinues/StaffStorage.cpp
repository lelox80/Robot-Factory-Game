#include "Arrival.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

// The study owns the room, material overrides and collision. Attach the socket kit
// to its streamed actor so it shares the same transform and unload lifetime.
void FArrival::BindStorage()
{
    if (Storage.IsValid() || Time<NextStorageCheck) return;
    NextStorageCheck=Time+1.;
    if (Hiding.bHidden || Hiding.Transition>=0) ResetPlayerActions();
    Hiding.Lockers.Reset();
    auto *Source=Asset<UStaticMesh>(TEXT("/Game/Arrival/Works/Changing"));
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        auto *Room=It->GetStaticMeshComponent();
        if (!Source || Room->GetStaticMesh()!=Source) continue;
        auto *Interior=Asset<UStaticMesh>(TEXT("/Game/Kits/StaffStorage/StaffInterior"));
        if (!Interior) return;
        auto Add=[&](UStaticMesh *Mesh,const FTransform &Relative)
        {
            auto *PartMesh=NewObject<UStaticMeshComponent>(*It);
            PartMesh->SetupAttachment(Room);
            PartMesh->SetMobility(EComponentMobility::Movable);
            PartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            PartMesh->SetCanEverAffectNavigation(false);
            PartMesh->SetStaticMesh(Mesh);
            PartMesh->SetMaterial(0,Room->GetMaterial(0));
            PartMesh->SetRelativeTransform(Relative);
            PartMesh->RegisterComponent();
            return PartMesh;
        };
        auto *Shell=Add(Interior,FTransform::Identity);
        TArray<FName> Sockets=Shell->GetAllSocketNames();
        Sockets.Sort(FNameLexicalLess());
        for (FName Socket : Sockets)
        {
            FString Kind,Index;
            if (!Socket.ToString().Split(TEXT("_"),&Kind,&Index) || !Kind.StartsWith(TEXT("Locker"))) continue;
            auto *Leaf=Asset<UStaticMesh>(TEXT("/Game/Kits/StaffStorage/")+Kind);
            if (!Leaf) continue;
            const FTransform Hinge=Shell->GetSocketTransform(Socket,RTS_Component);
            auto *DoorPanel=Add(Leaf,Hinge);
            const FTransform Pivot=DoorPanel->GetComponentTransform();
            FTransform Anchor(Pivot.GetRotation(),Pivot.TransformPosition(FVector(-45,-32,0)));
            Hiding.Lockers.Add({DoorPanel,Anchor,34.,48.});
        }
        if (Hiding.Lockers.IsEmpty())
        {
            Shell->DestroyComponent();
            return;
        }
        Storage=Shell;
        Room->SetHiddenInGame(true,false);
        UE_LOG(LogTemp,Display,TEXT("Staff storage ready: %d doors"),Hiding.Lockers.Num());
        break;
    }
}

void FArrival::ResetPlayerActions()
{
    Worker.Rig.Traverse.Stop(*this,true);
    if (Worker.Rig.Third) Worker.Rig.Toggle();
    const bool InLocker=Hiding.bHidden || Hiding.Transition>=0;
    if (Hiding.Transition>=0)
    {
        Player->SetIgnoreLookInput(false);
        Hiding.Transition=-1;
    }
    if (InLocker)
    {
        if (Hiding.Lockers.IsValidIndex(Hiding.Locker)) Hiding.Lockers[Hiding.Locker].Open(0);
        Hiding.Leave();
    }
    Hiding.Locker=INDEX_NONE;
}

bool FArrival::UpdateHiding(double Dt)
{
    if (Hiding.Transition>=0)
    {
        Hiding.Animate(Dt);
        return true;
    }
    if (bLocked || bOpen || Worker.Rig.Traverse.Active() || Movement->IsFalling() || Field.bHeld)
        return Hiding.bHidden;
    int32 Target=Hiding.bHidden ? Hiding.Locker : Hiding.TargetLocker();
    if (Target==INDEX_NONE) return false;
    if (Hit(EKeys::E) && !Hit(EKeys::SpaceBar)) Hiding.Begin(Target);
    return true;
}
