#include "BuilderLadder.h"
#include "MillPlan.h"
#include "Workshop.h"
#include "EngineUtils.h"

namespace BuilderLadder
{
// A wall ladder can end at the underside of a 20 cm slab.
constexpr double SlabTolerance = 30.;
constexpr double FloorGap = 2.;
constexpr double Speed = 165.;

static bool Clear(const FFactoryGame &Game, FVector From, FVector To)
{
    const auto Shape = FCollisionShape::MakeCapsule(Game.Pawn->GetSimpleCollisionRadius(),
                                                   Game.Pawn->GetSimpleCollisionHalfHeight());
    const FCollisionQueryParams Query(NAME_None, false, Game.Pawn);
    return !Game.World->SweepTestByChannel(From, To, FQuat::Identity, ECC_Pawn, Shape, Query) &&
           !Game.World->OverlapBlockingTestByChannel(To, FQuat::Identity, ECC_Pawn, Shape, Query);
}

// Require the foot and its edges on the same flat surface. A lone rung, rail or
// thin lip must never count as a landing, even if the body above it fits.
static bool Floor(const FFactoryGame &Game, FVector Foot, FVector &Center)
{
    const FVector Up = FVector::UpVector;
    const double Radius = Game.Pawn->GetSimpleCollisionRadius() * .85;
    const FCollisionQueryParams Query(NAME_None, false, Game.Pawn);
    auto Sample = [&](FVector At, double Range, FHitResult &Hit) {
        return Game.World->LineTraceSingleByChannel(Hit, At + Up * Range, At - Up * Range, ECC_Pawn, Query)
            && Hit.ImpactNormal.Z > .95;
    };
    FHitResult Hit;
    if (!Sample(Foot, SlabTolerance + 1, Hit)) return false;
    const FVector Base = Hit.ImpactPoint;
    for (const FVector &Offset : {FVector(Radius,0,0), FVector(-Radius,0,0), FVector(0,Radius,0), FVector(0,-Radius,0)})
        if (!Sample(Base + Offset, 2., Hit)) return false;
    Center = Base + Up * (Game.Pawn->GetSimpleCollisionHalfHeight() + FloorGap);
    return true;
}

static bool Landing(const FFactoryGame &Game, FVector Top, FVector Out, FVector &Exit)
{
    const FVector Side = FVector::UpVector ^ Out;
    // Test the far and both side edges of the Builder's ladder opening. Probe
    // beyond the cut too, for a walkway that begins slightly past the opening.
    for (double Reach : {115., 150.})
        for (const FVector &Direction : {Out, Side, -Side})
        {
            if (!Floor(Game, Top + Direction * Reach, Exit)) continue;
            const FVector Lip(Top.X, Top.Y, Exit.Z);
            if (Clear(Game, Game.Pawn->GetActorLocation(), Lip) && Clear(Game, Lip, Exit)) return true;
        }
    return false;
}
} // namespace BuilderLadder

void FBuilderLadder::Setup(UWorld *World)
{
    Rails.Reset();
    for (TActorIterator<AMillBuilding> It(World); It; ++It)
    {
        const FTransform Transform = It->GetActorTransform();
        for (const auto &Item : It->Plan.Items)
        {
            if (Item.Kind != TEXT("Ladder") || Item.H <= 0 || Item.W <= 0 || Item.D <= 0) continue;
            const FVector Center(Item.X + Item.W * .5, Item.Y + Item.D * .5, Item.BaseZ());
            const FVector Normal = FRotator(0, 90. * Item.Turn, 0).Vector();
            const double Depth = Item.Turn % 2 ? Item.D : Item.W;
            const FVector Face = Transform.TransformPosition(Center + Normal * (Depth * .5));
            const FVector Out = Transform.TransformVector(Normal).GetSafeNormal2D();
            Rails.Add(FRail{*It, Face, Out, Item.H * Transform.GetScale3D().Z});
        }
    }
}

void FBuilderLadder::Stop(FFactoryGame &Game, bool Falling)
{
    if (!Active()) return;
    Current = INDEX_NONE;
    Game.Player->SetIgnoreMoveInput(false);
    Game.Movement->SetMovementMode(Falling ? MOVE_Falling : MOVE_Walking);
}

void FBuilderLadder::Transfer(FFactoryGame &Game, EPhase Next, FVector Target, FVector Facing)
{
    Phase = Next;
    From = Game.Pawn->GetActorLocation();
    To = Target;
    View = Game.Player->GetControlRotation().GetNormalized();
    Yaw = FMath::FindDeltaAngleDegrees(View.Yaw, Facing.Rotation().Yaw);
    Progress = 0;
    Game.Sound("PlayerCloth", .45f);
}

FString FBuilderLadder::Update(FFactoryGame &Game, double Dt)
{
    using namespace BuilderLadder;
    if (Rails.IsEmpty() || Game.bOpen || Game.bMenuInput) return {};
    const FVector Position = Game.Pawn->GetActorLocation();
    const double Half = Game.Pawn->GetSimpleCollisionHalfHeight();
    const double Gap = Game.Pawn->GetSimpleCollisionRadius() + 6.;
    const FVector Up = FVector::UpVector;
    if (!Active())
    {
        if (!Game.Movement->IsMovingOnGround() || Game.Player->IsMoveInputIgnored() ||
            Game.Hit(EKeys::SpaceBar) || Game.Held.Contains(EKeys::C)) return {};
        int32 Best = INDEX_NONE;
        bool Above = false;
        double Nearest = 170.;
        FVector Start=FVector::ZeroVector;
        for (int32 Index = 0; Index < Rails.Num(); ++Index)
        {
            const auto &Rail = Rails[Index];
            const double Feet = Position.Z - Half - Rail.Face.Z;
            const bool AtTop = FMath::Abs(Feet - Rail.Height) <= SlabTolerance + 4.;
            if (!Rail.Building.IsValid() || (!AtTop && FMath::Abs(Feet) > 10.) ||
                ((Position - Rail.Face) | Rail.Out) < 0) continue;
            FVector Target = Rail.Face + Rail.Out * Gap;
            Target.Z = AtTop ? Position.Z : Rail.Face.Z + Half + FloorGap;
            const double Distance = FVector::Dist2D(Target, Position);
            if (Distance >= Nearest || (!AtTop && Distance > 100.) || !Clear(Game, Position, Target)) continue;
            // A sealed roof can be at exactly the right height. Only offer a
            // descent if the player can actually lower into the opening.
            if (AtTop && !Clear(Game, Target, Target - Up * FMath::Min(55., Rail.Height))) continue;
            Best = Index;
            Start = Target;
            Nearest = Distance;
            Above = AtTop;
        }
        if (Best == INDEX_NONE) return {};
        if (Game.CurrentGait() == Factory::EGait::Crawl || Game.CurrentGait() == Factory::EGait::Sneak)
            return TEXT("Stand to climb");
        if (!Game.Hit(EKeys::E)) return Above ? TEXT("E  Climb down") : TEXT("E  Climb ladder");
        Current = Best;
        Game.Movement->StopMovementImmediately();
        Game.Movement->DisableMovement();
        Game.Player->SetIgnoreMoveInput(true);
        Transfer(Game, EPhase::Mount, Start, -Rails[Best].Out);
    }
    else if (Game.Hit(EKeys::E) || !Rails[Current].Building.IsValid())
    {
        Stop(Game, true);
        return {};
    }

    if (Phase != EPhase::Climb)
    {
        Progress = FMath::Min(1., Progress + Dt / .36);
        const double Alpha = Factory::Smooth(Progress);
        const FVector Next = FMath::Lerp(From, To, Alpha);
        if (!Clear(Game, Position, Next))
        {
            Stop(Game, true);
            return TEXT("Path blocked");
        }
        Game.Pawn->SetActorLocation(Next, false, nullptr, ETeleportType::TeleportPhysics);
        Game.Player->SetControlRotation({View.Pitch * (1. - Alpha), View.Yaw + Alpha * Yaw, 0});
        if (Progress >= 1.)
        {
            if (Phase == EPhase::Exit)
            {
                Stop(Game);
                Game.Sound("PlayerBoot", .5f);
                return {};
            }
            Phase = EPhase::Climb;
        }
        return TEXT("W/S  Climb   E  Drop");
    }

    const auto &Rail = Rails[Current];
    auto Down = [&](FKey Key) { return Game.Held.Contains(Key) || Game.Player->IsInputKeyDown(Key); };
    const int Direction = int(Down(EKeys::W)) - int(Down(EKeys::S));
    if (Direction)
    {
        const FVector Foot = Rail.Face + Rail.Out * Gap;
        const FVector Top = Foot + Up * Rail.Height;
        FVector Next = Position + Up * (Direction * Speed * Dt);
        FVector Exit=FVector::ZeroVector;
        const bool Finishing = Direction > 0 && Next.Z >= Top.Z + Half - SlabTolerance - 5.;
        const bool Leaving = Direction < 0 && Next.Z <= Foot.Z + Half + FloorGap;
        if (Finishing)
        {
            if (!Landing(Game, Top, Rail.Out, Exit)) return TEXT("No exit   S  Down");
            Next.Z = FMath::Min(Next.Z, Exit.Z);
        }
        if (Leaving)
        {
            if (!Floor(Game, Foot, Next)) return TEXT("No floor   E  Drop");
        }
        if (!Clear(Game, Position, Next)) return Direction > 0 ? TEXT("Blocked   S  Down") : TEXT("Blocked   W  Up");
        Game.Pawn->SetActorLocation(Next, false, nullptr, ETeleportType::TeleportPhysics);
        if (Leaving)
        {
            Stop(Game);
            Game.Sound("PlayerBoot", .5f);
            return {};
        }
        if (Finishing && Next.Z >= Exit.Z) Transfer(Game, EPhase::Exit, Exit, Exit - Next);
    }
    return TEXT("W/S  Climb   E  Drop");
}

#if !UE_BUILD_SHIPPING
void FWorkshop::CheckBuilderLadder()
{
    // Run after the blockout's initial grounding check, before its walking route.
    // Generate the real collision, including the upper deck and its ladder opening.
    const FVector Origin(50000, 0, 0);
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    Params.ObjectFlags = RF_Transient;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto *Building = World->SpawnActor<AMillBuilding>(Origin, FRotator::ZeroRotator, Params);
    Expect(Building != nullptr, TEXT("spawn temporary Builder ladder test"));
    if (!Building) return;
    auto Add = [&](const TCHAR *Kind, int X, int Y, int Z, int W, int D, int H) -> FMillItem & {
        auto &Item = Building->Plan.Items.AddDefaulted_GetRef();
        Item.Id = Building->Plan.NextId++;
        Item.Kind = Kind;
        Item.X = X; Item.Y = Y; Item.Z = Z;
        Item.W = W; Item.D = D; Item.H = H;
        return Item;
    };
    Add(TEXT("Room"), 0, 0, 0, 1200, 1200, 800);
    Add(TEXT("Deck"), 0, 200, 400, 600, 400, 20);
    Add(TEXT("Ladder"), 0, 360, 0, 30, 80, 380).bMounted = true;
    auto &Opposite = Add(TEXT("Ladder"), 1170, 860, 0, 30, 80, 380);
    Opposite.bMounted = true;
    Opposite.Turn = 2;
    Add(TEXT("Ladder"), 560, 0, 0, 80, 30, 380).Turn = 1;
    Add(TEXT("Partition"), 500, 35, 260, 200, 120, 30);
    Building->FinishSpawning(FTransform(Origin));
    Ladder.Setup(World);

    // Exercise normal interaction, stance, capsule and controller state at the
    // smoke runner's fixed timestep without extending the map's timed route.
    const double Half = Pawn->GetSimpleCollisionHalfHeight();
    const FVector Base = Origin + FVector(100, 400, Half + 2.);
    auto Advance = [&](int Frames, FKey Key = EKeys::Invalid) {
        Pressed.Reset();
        Held.Reset();
        if (Key == EKeys::E) Pressed.Add(Key);
        else if (Key.IsValid()) Held.Add(Key);
        for (int Frame = 0; Frame < Frames; ++Frame) Workshop(1. / 45.);
    };
    Place(Base, 180);
    Advance(1, EKeys::E);
    Advance(55, EKeys::W);
    const FVector Pause = Pawn->GetActorLocation();
    Expect(Ladder.Active() && Player->IsMoveInputIgnored() && Movement->MovementMode == MOVE_None &&
           Pause.Z > Base.Z + 90 && Pause.Z < Base.Z + 200, TEXT("ladder grab and climb with movement locked"));
    Advance(10);
    Expect(Pawn->GetActorLocation().Equals(Pause, .1), TEXT("releasing W holds the rung"));
    Advance(125, EKeys::W);
    const FVector Upper = Pawn->GetActorLocation();
    Expect(!Ladder.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored() &&
           FMath::Abs(Upper.Z - Base.Z - 400) < 4. && Upper.X > Origin.X + 145,
           TEXT("ladder dismount across the opening onto the raised walkway"));
    Advance(1, EKeys::E);
    Advance(165, EKeys::S);
    Expect(!Ladder.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored() &&
           FMath::Abs(Pawn->GetActorLocation().Z - Base.Z) < 4., TEXT("climb down from deck to ground"));

    Place(Origin + FVector(600, 100, Half + 2.), -90);
    Advance(1, EKeys::E);
    Advance(90, EKeys::W);
    Expect(Ladder.Active() && Pawn->GetActorLocation().Z > Base.Z + 10 &&
           Pawn->GetActorLocation().Z + Half <= Origin.Z + 260., TEXT("climb stops under a solid obstruction"));
    Advance(65, EKeys::S);
    Expect(!Ladder.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored(),
           TEXT("reverse safely after a blocked climb"));

    Place(Origin + FVector(1100, 900, Half + 2.), 0);
    Advance(1, EKeys::E);
    Advance(150, EKeys::W);
    Expect(Ladder.Active() && Pawn->GetActorLocation().Z > Base.Z + 300 &&
           Pawn->GetActorLocation().Z < Base.Z + 380, TEXT("opposite ladder holds without an upper landing"));
    Advance(1, EKeys::E);
    Expect(!Ladder.Active() && Movement->IsFalling() && !Player->IsMoveInputIgnored(),
           TEXT("E releases ladder and restores gravity"));
    Place(Base, 180);
    Movement->SetMovementMode(MOVE_Walking);
    Advance(1, EKeys::E);
    Advance(45, EKeys::W);
    Expect(Ladder.Active(), TEXT("ladder can be grabbed again after release"));
    Action("builderReset");
    Advance(1);
    Expect(!Ladder.Active() && Movement->IsMovingOnGround() && !Player->IsMoveInputIgnored() &&
           Pawn->GetActorLocation().Equals(SpawnLocation, 3.), TEXT("Builder reset releases ladder controls"));
    Expect(World->DestroyActor(Building, false, false), TEXT("remove temporary Builder ladder test"));
    Ladder.Setup(World);
}
#endif
