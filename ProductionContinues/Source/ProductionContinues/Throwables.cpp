#include "FactoryGame.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

using namespace Factory;

void FFieldInteractions::Setup(FFactoryGame &Game)
{
    G = &Game;
    for (const auto &Pair : G->Bindings())
    {
        auto *Actor = Pair.Value;
        UStaticMesh *Mesh = Actor->GetStaticMeshComponent()->GetStaticMesh();
        if (!Mesh) continue;
        const FName Kind = Mesh->GetFName();
        if (Kind == "FirstAid" || Actor->ActorHasTag("HealthKit"))
            Kits.Add(Pair.Key);
        else if (Kind == "LooseStone" || Kind == "Tin" || Kind == "EnamelCup" ||
                 Kind == "Flask" || Actor->ActorHasTag("Throwable"))
        {
            double Speed = Kind == "LooseStone" ? 1100 : Kind == "Flask" ? 960 : 1050;
            double Radius = Kind == "Flask" ? 8 : Kind == "LooseStone" && Actor->GetActorScale3D().X < 1 ? 5 : 6;
            Throwables.Add(FThrowable{Pair.Key, Actor->GetActorTransform(), Radius, Speed});
        }
    }
    if (!Kits.IsEmpty()) G->LoadSounds(TEXT("Arrival"), {"Relay"});
    if (Throwables.IsEmpty()) return;
    G->LoadSounds(TEXT("Kits/ServiceAccess"), {"Cast","Impact"});
    auto *Segment = G->Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube"));
    auto *PathMaterial = G->Asset<UMaterialInterface>(TEXT("/Game/Kits/Field/M_Path"));
    for (int i = 0; i < 32; ++i)
    {
        auto *Arc = G->Bindings().FindRef(Indexed(TEXT("Arc"), i));
        if (!Arc)
        {
            Arc = G->World->SpawnActor<AStaticMeshActor>();
            Arc->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
        }
        Arc->SetActorHiddenInGame(true);
        Segments.Add(Arc);
        auto *Mesh = Arc->GetStaticMeshComponent();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(Segment);
        Mesh->SetMaterial(0, PathMaterial);
        Mesh->SetCastShadow(false);
    }
}
void FFieldInteractions::Preview(const TArray<FVector> &Points)
{
    int Count = FMath::Clamp(Points.Num() - 1, 0, 32);
    FVector Start = Count ? Points[0] : FVector::ZeroVector;
    for (int i = 0; i < Count; ++i)
    {
        auto *Segment = Segments[i].Get();
        const int Index = FMath::RoundToInt(double(i + 1) * (Points.Num() - 1) / Count);
        const FVector End = Points[Index], Axis = End - Start;
        const double Width = FMath::Clamp((End - G->Eye).Size() * .0028, .36, 2.);
        Segment->SetActorTransform(FTransform(Axis.Rotation(), (Start + End) * .5,
            FVector(Axis.Size() + .12, Width, Width) * .01));
        Segment->SetActorHiddenInGame(false);
        Start = End;
    }
    for (int i = Count; i < Visible; ++i)
        Segments[i]->SetActorHiddenInGame(true);
    Visible = Count;
}
void FFieldInteractions::ReturnHeldItem()
{
    if (!bHeld || !Throwables.IsValidIndex(Item)) return;
    const auto& Object=Throwables[Item];
    G->Part(Object.Name)->SetActorTransform(Object.Home);
    G->Hide(Object.Name,false);
    Preview({});
    bHeld=false;
    Item=INDEX_NONE;
}
void FFieldInteractions::Reset(bool RestoreKits)
{
    if (RestoreKits)
        for (auto Kit : Kits) G->Hide(Kit, false);
    ImpactActor.Reset();
    Flight.Reset();
    Preview({});
    bHeld = false;
    Recover = -1;
    Item = INDEX_NONE;
    for (const auto &Object : Throwables)
    {
        G->Part(Object.Name)->SetActorTransform(Object.Home);
        G->Hide(Object.Name, false);
    }
}
bool FFieldInteractions::CanReach(FName Name, double Aim) const
{
    const FVector Offset = G->Part(Name)->GetActorLocation() - G->Eye;
    if (Offset.Size() > 221 || (Offset | G->Forward) < Aim * Offset.Size())
        return false;
    FCollisionQueryParams Params(NAME_None, false, G->Pawn);
    Params.AddIgnoredActor(G->Part(Name));
    return !G->World->LineTraceTestByChannel(G->Eye, G->Eye + Offset, ECC_Visibility, Params);
}
void FFieldInteractions::PickUp(int Index)
{
    if (Busy() || !Throwables.IsValidIndex(Index)) return;
    Item = Index;
    bHeld = true;
    G->Sound("Impact", .22f);
    G->Part(Throwables[Item].Name)->SetActorScale3D(Throwables[Item].Home.GetScale3D() * .56);
}

FString FFieldInteractions::Update(double Dt)
{
    if (Item == INDEX_NONE)
    {
        if (G->Health < 100)
            for (FName Kit : Kits)
                if (!G->Part(Kit)->IsHidden() && CanReach(Kit, .974))
                {
                    if (G->Hit(EKeys::E))
                    {
                        G->ChangeHealth(100);
                        G->Hide(Kit, true);
                        G->Sound("Relay", .38f);
                    }
                    return TEXT("E");
                }
        double Best = .953;
        int Target = INDEX_NONE;
        for (int i = 0; i < Throwables.Num(); ++i)
        {
            FName Name = Throwables[i].Name;
            if (!G->Part(Name)->IsHidden() && CanReach(Name, Best))
            {
                Best = (G->Part(Name)->GetActorLocation() - G->Eye).GetSafeNormal() | G->Forward;
                Target = i;
            }
        }
        if (Target == INDEX_NONE)
            return {};
        if (G->Hit(EKeys::E))
        {
            PickUp(Target);
        }
        return TEXT("E");
    }
    const auto &Object = Throwables[Item];
    auto *Actor = G->Part(Object.Name);
    constexpr double Step = 1. / 35;
    if (!Flight.IsEmpty())
    {
        Progress = FMath::Min(Progress + Dt / Step, double(Flight.Num() - 1));
        const int Index = FMath::Min(int(Progress), Flight.Num() - 2);
        FVector Point = FMath::Lerp(Flight[Index], Flight[Index + 1], Progress - Index);
        double Spin = Progress * 17;
        Actor->SetActorLocationAndRotation(Point, FRotator(Spin, Spin * .43, 0));
        if (Progress >= Flight.Num() - 1)
        {
            Flight.Reset();
            UGameplayStatics::PlaySoundAtLocation(G->World, G->Sounds["Impact"], Point, 1.f);
            if (OnImpact && OnImpact(Point, ImpactActor.Get()))
            {
                G->Hide(Object.Name, true);
                Item = INDEX_NONE;
            }
            else
                Recover = G->Time + .75;
        }
        return {};
    }
    if (Recover >= 0)
    {
        if (G->Time >= Recover)
        {
            Actor->SetActorTransform(Object.Home);
            Recover = -1;
            Item = INDEX_NONE;
        }
        return {};
    }
    bool Aiming = G->Held.Contains(EKeys::RightMouseButton);
    FVector Hand = G->Eye + G->View.RotateVector(Aiming ? FVector(43, 10, -12) : FVector(43, 19, -14));
    Actor->SetActorLocationAndRotation(Hand, G->View);
    if (!Aiming)
    {
        Preview({});
        return TEXT("RMB");
    }
    // The flight uses the exact sweep samples displayed while aiming.
    FCollisionQueryParams Params(NAME_None, false, G->Pawn);
    Params.AddIgnoredActor(Actor);
    TArray<FVector> Path;
    Path.Reserve(96);
    AActor *TargetActor = nullptr;
    for (int i = 0; i < 96; ++i)
    {
        double T = Step * i;
        FVector Point = Hand + G->Forward * (Object.Speed * T) - FVector(0, 0, 490 * T * T);
        FHitResult Contact;
        if (G->World->SweepSingleByChannel(Contact, i ? Path.Last() : G->Eye, Point, FQuat::Identity, ECC_Visibility,
                                        FCollisionShape::MakeSphere(Object.Radius), Params))
        {
            if (i == 0)
                Path.Add(G->Eye);
            TargetActor = Contact.GetActor();
            Path.Add(Contact.Location);
            break;
        }
        Path.Add(Point);
    }
    if (G->Hit(EKeys::LeftMouseButton))
    {
        ImpactActor = TargetActor;
        Flight = MoveTemp(Path);
        Progress = 0;
        bHeld = false;
        Actor->SetActorScale3D(Object.Home.GetScale3D() * .82);
        G->Sound("Cast");
        Preview({});
        return {};
    }
    Preview(Path);
    return TEXT("LMB");
}
