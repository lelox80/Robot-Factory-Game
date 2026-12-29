#include "Stations.h"
#include "FactoryGame.h"
using namespace Factory;
void FTimedAction::TickPractice(FFactoryGame &Game,double &Time,double Dt)
{
    Time+=Dt;
    if (Update(Time,.65,2.62,Game.Hit(EKeys::SpaceBar)))
    {
        Game.Sound("Relay");
        Time=-1;
    }
    else if (Time>=2.62)
    {
        Game.Sound("Fault",.35f);
        Time=-1;
    }
}
namespace
{
const FName Findings[] = {"Full", "Blind", "Full", "Cut"};
}
bool FInspectionStation::Setup(FFactoryGame &Game)
{
    G = &Game;
    if (!G->Require({"Terminal", "Xray", "Beam", "Head0"}))
        return false;
    G->RegisterDisplay(G->Part("Terminal")->GetStaticMeshComponent());
    G->RegisterDisplay(G->Part("Xray")->GetStaticMeshComponent());
    while (G->Bindings().Contains(Indexed(TEXT("Head"), HeadCount))) ++HeadCount;
    for (FName Name : TArray<FName>{"Wait", "Accept", "Reject", "Travel", "Scan", "Good", "Bad", "Blank", "Full",
                                    "Blind", "Cut"})
        Frames.Add(Name, G->Asset<UMaterialInterface>(TEXT("/Game/Line/M_") + Name.ToString()));
    Reset();
    return true;
}
void FInspectionStation::Reset()
{
    bHold=bTestRun=false;
    Count=0;
    Elapsed=0;
    Finding=Findings[0];
    Phase="Travel";
    G->Show("Xray", Frames["Blank"]);
    Display("Travel");
    G->Hide("Beam",true);
}
void FInspectionStation::ToggleTestRun()
{
    bTestRun=!bTestRun;
    bHold=false;
    // At a pending verdict the first ungraded carrier should depart on the click.
    if (bTestRun && Phase=="Wait") Elapsed=1.5;
}
void FInspectionStation::Update(double Dt, bool Blocked)
{
    if (bHold)
    {
        Display("Held");
        return;
    }
    if (Shown=="Held") Display(Phase);
    const FTransform Anchor = G->Part("Terminal")->GetActorTransform();
    const FVector Origin = Anchor.GetLocation();
    const FQuat Rotation = Anchor.GetRotation();
    const FVector LocalEye = Rotation.UnrotateVector(G->Eye - Origin);
    const FVector Direction = Rotation.UnrotateVector(G->Forward);
    auto Change = [this](FName Next) {
        Phase = Next;
        Elapsed = 0;
        Display(Next);
        G->Hide("Beam", Next != "Scan");
    };
    Elapsed += Dt;
    if (Phase == "Travel")
    {
        double Progress = FMath::Min(1., Elapsed / 2.1);
        constexpr double Pitch = 114;
        const double Length = Pitch * HeadCount;
        for (int i = 0; i < HeadCount; ++i)
        {
            double Y = Wrap((i + Count - 1 + Progress) * Pitch - 124 + Length / 2, Length) - Length / 2;
            G->Move(Indexed(TEXT("Head"), i), Origin + Rotation.RotateVector(FVector(109, Y, -49)));
        }
        if (Progress >= 1)
            Change("Scan");
    }
    else if (Phase == "Scan")
    {
        double Progress = FMath::Min(1., Elapsed / 1.6);
        G->Move("Beam", Origin + Rotation.RotateVector(FVector(36, -124, 15 - 50 * Progress)));
        if (Progress >= 1)
        {
            G->Show("Xray", Frames[Finding]);
            Change("Wait");
        }
    }
    else if (Phase == "Wait")
    {
        // The maintenance run passes samples through without grading them.
        if (bTestRun)
        {
            Display("TestRun");
            if (Elapsed >= 1.5)
            {
                ++Count;
                Finding = Findings[Count % UE_ARRAY_COUNT(Findings)];
                G->Show("Xray", Frames["Blank"]);
                Change("Travel");
            }
            return;
        }
        FName Hover = "Wait";
        if (!Blocked && Direction.X > 0 && LocalEye.X < 0 && -LocalEye.X / Direction.X <= 180)
        {
            FVector Point = LocalEye - Direction * (LocalEye.X / Direction.X);
            double X = Point.Y * 8 + 256, Y = -Point.Z * 8 + 200;
            if (X >= 28 && X <= 484)
            {
                if (FMath::Abs(Y - 207) <= 45)
                    Hover = "Accept";
                if (FMath::Abs(Y - 319) <= 45)
                    Hover = "Reject";
            }
        }
        Display(Hover);
        if (Hover != "Wait" && G->Hit(EKeys::LeftMouseButton))
            Change((Hover == "Accept") == (Finding == "Full") ? "Good" : "Bad");
    }
    else if (Elapsed >= 1.5)
    {
        ++Count;
        Finding = Findings[Count < 4 ? Count : FMath::RandRange(0, 3)];
        G->Show("Xray", Frames["Blank"]);
        Change("Travel");
    }
}

void FHideouts::Setup(FFactoryGame &Game)
{
    G = &Game;
    for (const auto &Pair : G->Bindings())
    {
        FString Id = Pair.Key.ToString();
        if (!(Id.RemoveFromStart(TEXT("Door")) && Id.IsNumeric()) && !Pair.Value->ActorHasTag("LockerDoor"))
            continue;
        const FQuat Hinge = Pair.Value->GetActorQuat();
        FVector Center = Pair.Value->GetActorLocation() + Hinge.RotateVector(FVector(-39,-38,0));
        Lockers.Add(FLocker{Pair.Value->GetRootComponent(), FTransform(Hinge, Center)});
    }
}
int FHideouts::TargetLocker() const
{
    for (int i = 0; i < Lockers.Num(); ++i)
    {
        if (Checking == i || !Lockers[i].Door.IsValid()) continue;
        const auto &Anchor = Lockers[i].Center;
        const FVector Ray = Anchor.InverseTransformVectorNoScale(G->Forward);
        const FVector Eye = Anchor.InverseTransformPosition(G->Eye);
        if (Ray.X >= -.35) continue;
        double Distance = (Lockers[i].Front - Eye.X) / Ray.X;
        if (Distance <= 0 || Distance >= 165) continue;
        FVector Point = Eye + Ray * Distance;
        if (FMath::Abs(Point.Y) < Lockers[i].HalfWidth && Point.Z > 0 && Point.Z < 220) return i;
    }
    return INDEX_NONE;
}
void FHideouts::FLocker::Open(double Amount) const
{
    if (Door.IsValid()) Door->SetWorldRotation(Center.GetRotation()*FRotator(0,96*Amount,0).Quaternion());
}
void FHideouts::Inspect(int Index, double Opening)
{
    if (Checking != INDEX_NONE && Checking != Index)
    {
        const auto &Old = Lockers[Checking];
        Old.Open(0);
    }
    Checking = Index;
    if (Index != INDEX_NONE)
    {
        const auto &Slot = Lockers[Index];
        Slot.Open(Opening);
    }
}
void FHideouts::PullOut(FVector RobotLocation)
{
    Inspect(INDEX_NONE, 0);
    bDragged = true;
    ReturnLocation = Lockers[Locker].Center.TransformPosition({116,0,0});
    ReturnLocation.Z = Seat.Z;
    ReturnView = (RobotLocation - ReturnLocation).Rotation();
    Begin(Locker);
}
void FHideouts::Begin(int Index)
{
    if (!bHidden)
    {
        Locker = Index;
        ReturnLocation = G->Pawn->GetActorLocation();
        ReturnView = G->Player->GetControlRotation();
        Seat = Lockers[Index].Center.GetLocation() + FVector(0, 0, 166 - G->Eye.Z + ReturnLocation.Z);
        G->Player->SetIgnoreMoveInput(true);
        G->Movement->StopMovementImmediately();
        G->Movement->DisableMovement();
        G->Pawn->SetActorEnableCollision(false);
    }
    G->Player->SetIgnoreLookInput(true);
    StartView = G->Player->GetControlRotation();
    Transition = 0;
}
void FHideouts::Leave()
{
    G->Pawn->SetActorLocation(ReturnLocation, false, nullptr, ETeleportType::TeleportPhysics);
    G->Player->SetControlRotation(ReturnView);
    G->Pawn->SetActorEnableCollision(true);
    G->Movement->SetMovementMode(MOVE_Walking);
    G->Player->SetIgnoreMoveInput(false);
    bHidden = false;
}
void FHideouts::Animate(double Dt)
{
    Transition = FMath::Min(1., Transition + Dt / (bDragged ? .58 : 1.26));
    double Path = bHidden ? 1 - Transition : Transition;
    double Opening = Smooth(Path, .08, .36) - Smooth(Path, .72, 1);
    if (bDragged) Opening = 1 - Smooth(Transition, .68, 1);
    const auto &Slot = Lockers[Locker];
    const double Yaw = Slot.Center.Rotator().Yaw;
    Slot.Open(Opening);
    FVector Approach = Slot.Center.TransformPosition(FVector(126, 0, 0));
    Approach.Z = ReturnLocation.Z;
    FVector Pos =
        FMath::Lerp(ReturnLocation, Approach, Smooth(Path, 0, .32)) + (Seat - Approach) * Smooth(Path, .32, .79);
    double Dip = sin(UE_DOUBLE_PI * Smooth(Path, .25, .85));
    Pos.Z -= 10 * Dip;
    G->Pawn->SetActorLocation(Pos, false, nullptr, ETeleportType::TeleportPhysics);
    FRotator End = bHidden ? ReturnView : FRotator(0, Yaw, 0);
    double Turn = bHidden ? Smooth(Transition, .31, .94) : Smooth(Transition, .42, .87);
    double Delta = Wrap(End.Yaw - StartView.Yaw + 180, 360) - 180;
    if (FMath::Abs(Delta) > 90)
        Delta -= copysign(360., Delta);
    double Pitch = StartView.Pitch + (Wrap(End.Pitch - StartView.Pitch + 180, 360) - 180) * Turn;
    G->Player->SetControlRotation({Pitch - 6 * Dip, StartView.Yaw + Delta * Turn, 0});
    if (Transition >= 1)
    {
        Transition = -1;
        G->Player->SetIgnoreLookInput(false);
        if (bHidden)
        {
            bDragged = false;
            Leave();
        }
        else
            bHidden = true;
    }
}
