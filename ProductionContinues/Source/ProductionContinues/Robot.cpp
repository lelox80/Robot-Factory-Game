#include "Robot.h"
#include "Stations.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/StaticMesh.h"
#include "Kismet/KismetSystemLibrary.h"

using namespace Factory;

bool FRobot::LoadMotion(const FString &Name, FMotion *Motion)
{
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("RobotMotion") / Name)) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
        return false;

    // Resolve each joint once. The three exports may use different key orders.
    auto ReadFrames = [&](const TArray<TSharedPtr<FJsonValue>> &Data, TArray<FPose> &Out) {
        for (auto &Value : Data)
        {
            auto Object = Value->AsObject();
            if (!Object)
                return false;
            if (Bones.IsEmpty())
            {
                for (const auto &Field : Object->Values)
                {
                    const FString Joint(Field.Key);
                    FName Key(*(TEXT("A_") + Joint));
                    if (!Game->Require({Key}))
                        return false;
                    Bones.Add(Joint);
                    Links.Add(Game->Part(Key));
                }
            }
            FPose &FrameData = Out.AddDefaulted_GetRef();
            FrameData.Reserve(Bones.Num());
            for (const FString &Bone : Bones)
            {
                const TArray<TSharedPtr<FJsonValue>> *Values = nullptr;
                if (!Object->TryGetArrayField(Bone, Values) || Values->Num() != 7)
                    return false;
                double V[7];
                for (int i = 0; i < 7; ++i)
                    if (!(*Values)[i]->TryGetNumber(V[i]))
                        return false;
                FrameData.Emplace(FQuat(V[3], V[4], V[5], V[6]).GetNormalized(), FVector(V[0], V[1], V[2]));
            }
        }
        return !Out.IsEmpty() && !Links.IsEmpty();
    };
    if (Motion)
    {
        Motion->Stride = Root->GetNumberField(TEXT("stride"));
        for (auto &Cycle : Root->GetArrayField(TEXT("cycles")))
        {
            auto &Sequence = Motion->Cycles.AddDefaulted_GetRef();
            if (!ReadFrames(Cycle->AsArray(), Sequence) || Sequence.Num() != Motion->Cycles[0].Num())
                return false;
        }
        return Motion->Stride > 0 && Motion->Cycles.Num() == 6;
    }
    for (auto &Value : Root->GetArrayField(TEXT("hits")))
        Hits.Add(int(Value->AsNumber()));
    for (auto &Value : Root->GetArrayField(TEXT("steps")))
        Steps.Add(int(Value->AsNumber()));
    return Hits.Num() == 4 && ReadFrames(Root->GetArrayField(TEXT("frames")), Frames) && Frames.Num() > 216;
}
bool FRobot::Setup(FFactoryGame &Owner, FHideouts &Hideouts)
{
    Hiding = &Hideouts;
    Game = &Owner;
    if (!Game->Require({"Bulkhead0"})) return false;
    Hinge = Game->Part("Bulkhead0")->GetActorTransform();
    StartPose = FTransform(Hinge.GetRotation(), Hinge.TransformPosition({68,-92,1}));
    for (int i = 0; ; ++i)
    {
        auto *Marker = Owner.Bindings().FindRef(Indexed(TEXT("Patrol"), i));
        if (!Marker) break;
        Patrol.Add(Marker->GetActorLocation());
    }
    // Static plan for the debug radar only. Gameplay uses live world traces.
    for (TActorIterator<AStaticMeshActor> It(Game->World); It; ++It)
    {
        auto *Mesh = It->GetStaticMeshComponent();
        if (!Mesh->IsCollisionEnabled() || Mesh->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block) continue;
        FBox Box = Mesh->Bounds.GetBox();
        if (Box.Max.Z > Hinge.GetLocation().Z + 80 && Box.Min.Z < Hinge.GetLocation().Z + 180)
            Cover.Emplace(FVector2D(Box.Min), FVector2D(Box.Max));
    }
    if (!LoadMotion(TEXT("actuator.json"), nullptr) || !LoadMotion(TEXT("patrol.json"), &Walk) ||
        !LoadMotion(TEXT("zombie_run.json"), &Run))
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid Type A motion data or missing mechanical parts"));
        return false;
    }
    // The exported head pivots about the rig origin, facing local +Y.
    if (auto *Part = Game->Bindings().FindRef("A_Head"))
    {
        if (const UStaticMesh *Mesh = Part->GetStaticMeshComponent()->GetStaticMesh())
        {
            Head = Part;
            const FBox Bounds = Mesh->GetBoundingBox();
            SensorMount = Bounds.GetCenter();
            SensorMount.Y = Bounds.Max.Y + 1.;
        }
    }
    for (int i = 0; i < 5; ++i)
    {
        auto *Mesh = Game->Asset<UStaticMesh>(FString::Printf(TEXT("/Game/Breach/SM_Bulkhead%d"), i));
        if (!Mesh)
            return false;
        Stages.Add(Mesh);
    }
    Game->LoadSounds(TEXT("Breach"), {"Latch"});
    for (int i = 1; i <= 4; ++i)
        Game->LoadSounds(TEXT("Breach"), {Indexed(TEXT("Hammer_"), i), Indexed(TEXT("Metall_Gehen_"), i),
                                          Indexed(TEXT("Metall_Rennen_"), i)});
    bTest = FParse::Param(FCommandLine::Get(), TEXT("BreachTest"));
    // Workshop starts safe. Replaying a breach keeps the operator's F1 choice.
    if (Owner.Scenario == "Workshop") Owner.bPeaceful = true;
    Reset();
    return true;
}
void FRobot::ClearIntent()
{
    CancelSearch();
    Path.Reset();
    BlowTime=0;
    Drill=false;
    RouteIndex = INDEX_NONE;
    bCaught = bVisible = bHeard = false;
    Vigilance = Memory = 0;
}
void FRobot::Reset()
{
    if (bControlled) ReleaseControl();
    else ClearIntent();
    bRunning = bWalking = false;
    Phase = Blend = Clock = 0;
    StepIndex = Stage = 0;
    Frame = -1;
    FVector Entry = Hinge.TransformPosition({68, 94.24, 0});
    Position = FVector2D(Entry);
    Floor = Entry.Z;
    Heading = FMath::DegreesToRadians(Hinge.Rotator().Yaw + 90);
    auto *Door = Game->Part("Bulkhead0");
    Door->GetStaticMeshComponent()->SetStaticMesh(Stages[0]);
    Door->SetActorTransform(Hinge);
    Pose(Frames[0], StartPose);
}
void FRobot::Pose(const FPose &Transforms, const FTransform &Root)
{
    for (int i = 0; i < Links.Num(); ++i)
    {
        FTransform Target = Transforms[i] * Root;
        Links[i]->SetActorLocationAndRotation(Target.GetLocation(), Target.GetRotation(), false, nullptr,
                                              ETeleportType::TeleportPhysics);
    }
}
bool FRobot::TakeControl()
{
    if (bControlled || !Game || !IsValid(Game->Player) || !IsValid(Head))
        return false;
    if (Frame < 216)
    {
        // Reset stores the landing point relative to the hinge. Finish the breach
        // silently at that point, just as the last authored frame would.
        FHitResult Ground;
        if (!GroundAt(Position, Ground) || Ground.ImpactNormal.Z < .7)
            return false;
        Floor = Ground.ImpactPoint.Z;
        Frame = 216;
        Clock = Frame;
        Stage = Stages.Num() - 1;
        auto *Door = Game->Part("Bulkhead0");
        Door->GetStaticMeshComponent()->SetStaticMesh(Stages[Stage]);
        PoseDoor(Door, Frame);
    }
    ClearIntent();
    if (!bWalking) Phase = Blend = 0;
    bRunning = bWalking = bControlled = true;
    MoveRig(0, 0, Heading, true);

    // Hide only in the operator's view. Other cameras still see the complete unit.
    bHidHead = !Game->Player->HiddenActors.Contains(Head);
    if (bHidHead) Game->Player->HiddenActors.Add(Head);
    return true;
}

void FRobot::ReleaseControl()
{
    if (!bControlled) return;
    if (bHidHead && IsValid(Game->Player))
        Game->Player->HiddenActors.RemoveSingle(Head);
    // Preserve the driven feet, heading and gait. The next AI tick must plan
    // from here, even if a different station immediately takes over again.
    bControlled = bHidHead = false;
    ClearIntent();
}

FTransform FRobot::SensorTransform() const
{
    if (!IsValid(Head)) return FTransform::Identity;
    const FTransform &T = Head->GetActorTransform();
    const FRotator Aim = bControlled ? FRotator(0, FMath::RadiansToDegrees(Heading), 0)
                                     : T.GetUnitAxis(EAxis::Y).Rotation();
    return FTransform(Aim, T.TransformPosition(SensorMount));
}

void FRobot::Sound(FName Name, double Volume, double Pitch)
{
    UGameplayStatics::PlaySoundAtLocation(Game->World, Game->Sounds[Name], Hinge.TransformPosition({68,12,150}), Volume*ListenerGain, Pitch);
}
void FRobot::Update(double Dt, bool Replay, bool Concealed)
{
    if (bControlled && !Replay) return;
    if (bTest)
        Dt = 1. / 30;
    double Old = Age;
    Age += Dt;
    if (bTest && Age < 1)
        Game->Player->SetControlRotation({-6, -99, 0});
    if (Replay)
    {
        Reset();
        bRunning = true;
    }
    if (!bRunning)
    {
        FVector Delta = Hinge.TransformPosition({68,0,145}) - Game->Eye;
        if (Old < 5 && Age >= 5)
            Sound("Hammer_4", .48f, .85f);
        if (Age < 2 || Delta.Size() < 145 || (Game->Forward | Delta.GetSafeNormal()) < .84)
            return;
        bRunning = true;
    }
    if (Frame >= 216)
    {
        Advance(Dt, Concealed);
        return;
    }
    Clock += Dt * 24;
    int Next = FMath::Min(int(Clock), 216);
    if (Next == Frame)
        return;
    Pose(Frames[Next], StartPose);
    auto Crossed = [&](int At) { return Frame < At && Next >= At; };
    auto *Door = Game->Part("Bulkhead0");
    for (int i = 0; i < Hits.Num(); ++i)
    {
        if (!Crossed(Hits[i]))
            continue;
        Stage = i + 1;
        Door->GetStaticMeshComponent()->SetStaticMesh(Stages[Stage]);
        Sound(Indexed(TEXT("Hammer_"), Stage), .78f + i * .07f);
    }
    if (Crossed(111))
        Sound("Latch", .83f, .81f);
    for (int i = 0; i < Steps.Num(); ++i)
        if (Crossed(Steps[i]))
            Sound(Indexed(TEXT("Metall_Gehen_"), i % 4 + 1), .58f);
    PoseDoor(Door, Next);
    if (bTest)
        for (int At : {12, 24, 93, 109, 136, 145, 160, 177, 192, 208})
            if (Crossed(At))
                UKismetSystemLibrary::ExecuteConsoleCommand(Game->World, TEXT("shot"));
    Frame = Next;
}

void FRobot::PoseDoor(AStaticMeshActor *Door, int At)
{
    double Elapsed = Stage ? At - Hits[Stage - 1] : 100;
    double Kick = (2 + Stage) * exp(-Elapsed * .38) * cos(Elapsed * 1.35);
    double Yaw = 89 * Smooth(At, 111, 125);
    if (At > 125)
        Yaw += 3 * sin((At - 125) * .48) * exp(-(At - 125) * .11);
    Door->SetActorLocationAndRotation(Hinge.TransformPosition({0,Kick,0}), Hinge.GetRotation() * FRotator(0,Yaw,0).Quaternion());
}
