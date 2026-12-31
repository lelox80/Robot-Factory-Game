#include "FactoryWorld.h"
#include "FactoryStation.h"
#include "Arrival.h"
#include "Workshop.h"
#include "GameFramework/PlayerInput.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Engine/SpotLight.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Factory;

static constexpr const TCHAR *RetroNames[] = {
    TEXT("Off"), TEXT("15-bit dither"), TEXT("288p + dither"), TEXT("Composite CRT"),
    TEXT("PS1 Balanced 432p"), TEXT("PS1 Grit 360p"), TEXT("PS1 Raw 240p"),
    TEXT("PS2 Soft 540p"), TEXT("PS2 Video 480i"), TEXT("RGB Monitor")
};
static constexpr int RetroCount = UE_ARRAY_COUNT(RetroNames);
// Preserve the original command-line IDs. The live controls step from fine to coarse, then video.
static constexpr int RetroOrder[] = {0, 1, 7, 4, 5, 2, 6, 8, 3, 9};
static_assert(UE_ARRAY_COUNT(RetroOrder) == RetroCount);

bool UFactoryWorld::DoesSupportWorldType(EWorldType::Type Type) const
{
    return Type == EWorldType::Game || Type == EWorldType::PIE;
}
TStatId UFactoryWorld::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UFactoryWorld, STATGROUP_Tickables);
}
void UFactoryWorld::Deinitialize()
{
    if (Game)
    {
        Game->Stations.End();
        Game->CloseMenu();
    }
    Game.Reset();
    Super::Deinitialize();
}
void UFactoryWorld::AddStation(AFactoryStation* Station)
{
    if (Game) Game->Stations.Add(Station);
    else RetryAt=0;
}
void UFactoryWorld::Tick(float DeltaSeconds)
{
    UWorld *Current = GetWorld();
    if (!Current->HasBegunPlay() || Current->bIsTearingDown)
        return;
    if (Game && !Game->Valid())
    {
        Game->Stations.End();
        Game->CloseMenu();
        Game.Reset();
    }
    if (!Game)
    {
        if (Current->GetTimeSeconds() < RetryAt)
            return;
        RetryAt = Current->GetTimeSeconds() + .4;
        FString Map = UGameplayStatics::GetCurrentLevelName(Current, true);
        bool Standalone=false;
        if (Map != "THALOS" && Map != "Workshop" && Map != "Line03")
        {
            bool bOptIn = false;
            for (TActorIterator<AStaticMeshActor> It(Current); It; ++It)
                if (It->ActorHasTag("Kit_Aim"))
                {
                    bOptIn = true;
                    break;
                }
            Standalone=!bOptIn;
            if (Standalone && !TActorIterator<AFactoryStation>(Current))
            {
                RetryAt = MAX_flt;
                return;
            }
        }
        auto *Controller = Current->GetFirstPlayerController();
        if (!Controller || !Controller->PlayerCameraManager || !Controller->GetCharacter())
            return;
        if (Map == "THALOS")
            Game = MakeShared<FArrival>();
        else
            Game = MakeShared<FWorkshop>();
        Game->bStationsOnly=Standalone;
        if (!Game->Start(Controller, Controller->GetCharacter(), Map))
        {
            Game->Stations.End();
            Game.Reset();
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("Factory ready: %s"), *Map);
    }
    Game->Update(FMath::Min(0.1, double(DeltaSeconds)));
}

bool FFactoryGame::Valid() const
{
    return IsValid(Player) && IsValid(Pawn) && Player->GetPawn() == Pawn && IsValid(Camera);
}
bool FFactoryGame::Require(std::initializer_list<FName> Names)
{
    for (FName Name : Names)
        if (!Parts.Contains(Name))
        {
            UE_LOG(LogTemp, Warning, TEXT("Factory waiting for %s"), *Name.ToString());
            return false;
        }
    return true;
}
bool FFactoryGame::RequireSeries(const TCHAR *Prefix, int Count)
{
    for (int i = 0; i < Count; ++i)
        if (!Require({Indexed(Prefix, i)}))
            return false;
    return true;
}
bool FFactoryGame::Start(APlayerController *Controller, ACharacter *Character, const FString &Map)
{
    Player = Controller;
    Pawn = Character;
    World = Pawn->GetWorld();
    Camera = Pawn->FindComponentByClass<UCameraComponent>();
    Movement = Pawn->GetCharacterMovement();
    if (!Camera || !Movement || (!bStationsOnly && !Camera->GetAttachParent()))
        return false;
    Scenario = Map;
#if !UE_BUILD_SHIPPING
    // Older development builds could persist this debug shortcut in local
    // input settings. R belongs to the active station or the death screen.
    if (Player->PlayerInput)
        Player->PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& B){
            return B.Key==EKeys::R && B.Command.Equals(TEXT("RestartLevel"),ESearchCase::IgnoreCase);
        });
#endif
    if (bStationsOnly)
    {
        LoadSounds(TEXT("Arrival"), {"Relay"});
        LoadSounds(TEXT("Hall"), {"Fault"});
        Stations.Start(*this,nullptr);
        return !bLoadFailed;
    }
    bArrival = Map == "THALOS";
    bLineOnly = Map == "Line03";
    const FString Prefix = bArrival ? TEXT("Arrival_") : TEXT("QC_");
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        for (FName Tag : It->Tags)
        {
            FString Name = Tag.ToString();
            if (Name.RemoveFromStart(Prefix) || Name.RemoveFromStart(TEXT("Kit_")))
                Parts.Add(FName(*Name), *It);
        }
    if (!Require({"Aim"}) || (!bLineOnly && !Require({"Menu", "Hint"})))
        return false;
    MeshOrigin = Camera->GetAttachParent()->GetRelativeLocation();
    StandingHeight = Pawn->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    if (!Setup() || bLoadFailed)
        return false;
    if (!bLineOnly)
        Field.Setup(*this);
    SetupVitals();
    auto Attach = [this](FName Name, FVector Location) {
        auto *Actor = Part(Name);
        Actor->AttachToComponent(Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        Actor->SetActorRelativeLocation(Location);
    };
    Attach("Aim", {22, 0, 0});
    if (!bLineOnly)
    {
        Attach("Menu", {19, 0, 0});
        Attach("Hint", {19, 0, -6});
        Part("Menu")->SetActorScale3D({1, .32, .32});
        Part("Hint")->SetActorScale3D({1, .081, .020});
        Hide("Menu", true);
        Hide("Hint", true);
        LoadSounds(TEXT("Hall"), {"PlayerBoot", "PlayerCloth"});
        Lenses[1] = Asset<UMaterialInterface>(TEXT("/Game/Lens/M_Fisheye"));
        Lenses[2] = Asset<UMaterialInterface>(TEXT("/Game/Lens/M_ReverseLens"));
        SetLens(2);
#if !UE_BUILD_SHIPPING
        const int Graphics = Rows.IndexOfByPredicate([](const FMenuRow &Row) { return Row.Action == "lighting"; });
        if (Graphics != INDEX_NONE)
        {
            Rows.Insert(FMenuRow{TEXT("Graphics"), EKeys::F, TEXT("Retro filter"), "retro"}, Graphics + 1);
            Rows.Insert(FMenuRow{TEXT("Graphics"), EKeys::End, TEXT("Reset retro filter"), "retroOff"}, Graphics + 2);
        }
        if (Scenario=="Workshop" && FParse::Param(FCommandLine::Get(), TEXT("LineDeskStart")))
            Action("lineDesk");
        if (Scenario=="Workshop" && FParse::Param(FCommandLine::Get(), TEXT("SystemsStart")))
            Action("labSignal");
        if (Scenario=="Workshop" && FParse::Param(FCommandLine::Get(), TEXT("RobotStart")))
            Action("labRemote");
        if (Scenario=="Workshop")
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("FloodStart"))) Action("serviceFlood");
            else if (FParse::Param(FCommandLine::Get(),TEXT("CabinetStart"))) Action("serviceCabinet");
            else if (FParse::Param(FCommandLine::Get(),TEXT("DoorStart"))) Action("serviceDoor");
            if (FParse::Param(FCommandLine::Get(),TEXT("MemoryStart"))) Action("serviceCard");
            if (FParse::Param(FCommandLine::Get(),TEXT("DuctStart"))) Action("serviceVent");
        }
#endif
    }
    int Mode = 4;
#if !UE_BUILD_SHIPPING
    int Override;
    if (FParse::Value(FCommandLine::Get(),TEXT("RetroFilter="),Override) && Override>=0 && Override<RetroCount)
        Mode=Override;
#endif
    SetRetroFilter(Mode);
    return !bLoadFailed;
}
void FFactoryGame::Move(FName Name, FVector Location)
{
    Part(Name)->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
}
void FFactoryGame::Hide(FName Name, bool Hidden)
{
    auto *Actor = Part(Name);
    if (Actor->IsHidden() != Hidden)
        Actor->SetActorHiddenInGame(Hidden);
}
void FFactoryGame::Show(FName Name, UMaterialInterface *Material)
{
    Hide(Name, !Material);
    auto *Mesh = Part(Name)->GetStaticMeshComponent();
    if (Material && Mesh->GetMaterial(0) != Material)
        Mesh->SetMaterial(0, Material);
}
void FFactoryGame::LoadSounds(const FString &Folder, std::initializer_list<FName> Names)
{
    for (FName Name : Names)
        Sounds.Add(Name, Asset<USoundBase>(TEXT("/Game/") + Folder + TEXT("/A_") + Name.ToString()));
}
void FFactoryGame::Sound(FName Name, float Volume, float Pitch)
{
    // Failures still use each device's lamps and mechanical feedback.
    if (Name==TEXT("Fault")) return;
    if (auto* Clip=Sounds.FindRef(Name)) UGameplayStatics::PlaySound2D(World, Clip, Volume, Pitch);
}
void FFactoryGame::SetLens(int Mode)
{
    if (Lenses[Lens])
        Camera->RemoveBlendable(Lenses[Lens]);
    Lens = Mode;
    if (Lenses[Lens])
        Camera->AddOrUpdateBlendable(Lenses[Lens], 1);
}
const TCHAR *FFactoryGame::RetroFilterName() const
{
    return RetroNames[RetroFilter];
}
void FFactoryGame::RegisterDisplay(UStaticMeshComponent *Glass)
{
    // Reserve stencil 73 for the visible face of world-space monitors, never the cabinet.
    Displays.AddUnique(Glass);
    Glass->SetCustomDepthStencilValue(73);
    Glass->SetRenderCustomDepth(RetroFilter != 0);
}
void FFactoryGame::CycleRetroFilter(int Direction)
{
    const int Index = MakeArrayView(RetroOrder).Find(RetroFilter);
    SetRetroFilter(RetroOrder[(Index + RetroCount + Direction) % RetroCount]);
}
void FFactoryGame::SetRetroFilter(int Mode)
{
    if (Mode < 0 || Mode >= RetroCount || Mode == RetroFilter)
        return;
    if (Mode == 0)
        Camera->RemoveBlendable(RetroFX.Get());
    else
    {
        // Keep the existing lens and vitals intact when swapping presets.
        if (!RetroFX.IsValid())
        {
            auto *Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Lens/M_RetroFilters"));
            if (!Base)
            {
                UE_LOG(LogTemp, Warning, TEXT("Retro filter material unavailable"));
                return;
            }
            RetroFX.Reset(UMaterialInstanceDynamic::Create(Base, Camera));
        }
        RetroFX->SetScalarParameterValue("RetroPreset", float(Mode));
        Camera->AddOrUpdateBlendable(RetroFX.Get(), 1);
    }
    if ((RetroFilter == 0) != (Mode == 0))
        for (const auto &Glass : Displays)
            if (Glass.IsValid()) Glass->SetRenderCustomDepth(Mode != 0);
    RetroFilter = Mode;
    UE_LOG(LogTemp, Display, TEXT("Retro filter: %s"), RetroFilterName());
}
void FFactoryGame::Place(FVector Location, double Yaw)
{
    Movement->StopMovementImmediately();
    Stance = Gait = EGait::Walk;
    HoldTime = -1;
    EyeDrop = StepDistance = 0;
    Pawn->GetCapsuleComponent()->SetCapsuleHalfHeight(StandingHeight);
    Camera->GetAttachParent()->SetRelativeLocation(MeshOrigin);
    Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
    Player->SetControlRotation({0, Yaw, 0});
}
void FFactoryGame::Update(double Dt)
{
    Time += Dt;
    Held.Reset();
    Pressed.Reset();
    auto Read = [this](const FKey &Key) {
        if (Player->IsInputKeyDown(Key))
            Held.Add(Key);
        if ((Held.Contains(Key) && !PreviousKeys.Contains(Key)) || Player->WasInputKeyJustPressed(Key))
            Pressed.Add(Key);
    };
    for (const FKey &Key : {EKeys::E, EKeys::R, EKeys::F1, EKeys::F2, EKeys::C, EKeys::LeftShift,
                            EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::B, EKeys::LeftControl, EKeys::RightControl,
                            EKeys::RightShift, EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::SpaceBar,
                            EKeys::Enter, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right})
        Read(Key);
    for (const auto &Row : Rows)
        Read(Row.Key);
#if !UE_BUILD_SHIPPING
    Read(EKeys::PageUp);
    Read(EKeys::PageDown);
#endif
    PreviousKeys = Held;
    if (bStationsOnly)
    {
        Eye=Camera->GetComponentLocation();
        Forward=Camera->GetForwardVector();
        if (Hit(EKeys::F1)) bOpen=true;
        Stations.Update(Dt,!bOpen && Movement->IsMovingOnGround(),false);
        bOpen=false;
        return;
    }
#if !UE_BUILD_SHIPPING
    static const bool RunTests = FParse::Param(FCommandLine::Get(), TEXT("FactorySmokeTest"));
    static const bool CaptureRetro = FParse::Param(FCommandLine::Get(), TEXT("RetroShots"));
    if (CaptureRetro && !bLineOnly)
        RetroShots(++TestStep);
    else if (RunTests)
    {
        Dt = 1.0 / 45;
        TestFrame(++TestStep);
    }
#endif
    if (!bLineOnly && !HasDied())
    {
        if (bCloseRequested)
            bOpen = false;
        else if (Hit(EKeys::F1) && CanOpenMenu())
            bOpen = !bOpen;
#if !UE_BUILD_SHIPPING
        if (FilterNotice && (Time >= FilterNoticeUntil || bOpen)) UpdateFilterNotice(false);
        if (!bOpen && CanOpenMenu() && (Hit(EKeys::PageUp) || Hit(EKeys::PageDown) || Hit(EKeys::End)))
        {
            if (Hit(EKeys::End)) SetRetroFilter(0);
            else CycleRetroFilter(Hit(EKeys::PageUp) ? 1 : -1);
            UpdateFilterNotice(true);
        }
#endif
        if (bOpen && (Pressed.Num() || ClickedRow != INDEX_NONE))
            Navigate();
        else if (!bOpen && CanOpenMenu())
        {
            if (Hit(EKeys::One))
                UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("r.ScreenPercentage 28"));
            if (Hit(EKeys::Two))
                UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("r.ScreenPercentage 40"));
            if (Hit(EKeys::Three))
                UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("r.ScreenPercentage 100"));
        }
    }
    if (bOpen || bMenuInput)
    {
        Pressed.Reset();
        Held.Reset();
    }
    Player->PlayerCameraManager->GetCameraViewPoint(Eye, View);
    Forward = View.Vector();
    Play(Dt);
    SyncMenu();
    UpdateVitals(Dt);
    if (!bLineOnly && !HasDied())
        DrawPanel(Dt);
}
void FFactoryGame::Navigate()
{
    Refresh = 0;
    FName Command;
    if (Rows.IsValidIndex(ClickedRow))
    {
        Selected = ClickedRow;
        Command = Rows[Selected].Action;
        ClickedRow = INDEX_NONE;
    }
    for (int i = 0; i < Rows.Num(); ++i)
        if (Command.IsNone() && Hit(Rows[i].Key))
        {
            Selected = i;
            Command = Rows[i].Action;
            break;
        }
    if (Command.IsNone())
    {
        const int Count = Rows.Num();
        if (Hit(EKeys::Up) || Hit(EKeys::Down))
            Selected = (Selected + (Hit(EKeys::Down) ? 1 : Count - 1)) % Count;
        if (Hit(EKeys::Left) || Hit(EKeys::Right))
        {
            int Direction = Hit(EKeys::Right) ? 1 : Count - 1;
            FString Group = Rows[Selected].Group;
            for (int i = 0; i < Count && Rows[Selected].Group == Group; ++i)
                Selected = (Selected + Direction) % Count;
            while (Selected > 0 && Rows[Selected - 1].Group == Rows[Selected].Group)
                --Selected;
        }
        if (Hit(EKeys::Enter) || Hit(EKeys::SpaceBar))
            Command = Rows[Selected].Action;
    }
    if (Command == "exhaust" || Command == "heal" || Command == "hurt")
    {
        bOpen = false;
        if (Command == "exhaust")
        {
            if (Meter.IsValid())
                Meter->SetFloatingPointPropertyValue(Meter->ContainerPtrToValuePtr<void>(Pawn), 0.);
            if (Recovering.IsValid())
                Recovering->SetPropertyValue_InContainer(Pawn, true);
        }
        else
            ChangeHealth(Command == "heal" ? 100 : 12 - Health);
    }
    else if (Command == "fast")
    {
        bFast = !bFast;
        Pawn->CustomTimeDilation = bFast ? 2 : 1;
    }
    else if (Command == "fisheye")
        SetLens((Lens + 1) % 3);
    else if (Command == "retro")
        CycleRetroFilter(Held.Contains(EKeys::LeftShift) || Held.Contains(EKeys::RightShift) ? -1 : 1);
    else if (Command == "retroOff")
        SetRetroFilter(0);
    else if (Command == "lighting")
    {
        bLighting = !bLighting;
        for (TActorIterator<ASpotLight> It(World); It; ++It)
            if (It->ActorHasTag("WorkshopAccent"))
                It->GetLightComponent()->SetVisibility(bLighting);
        UKismetSystemLibrary::ExecuteConsoleCommand(World, bLighting ? TEXT("r.VolumetricFog 1")
                                                                     : TEXT("r.VolumetricFog 0"));
    }
    else if (Command == "noise")
        bNoise = !bNoise;
    else if (Command == "vision")
        bVision = !bVision;
    else if (Command == "peaceful")
        bPeaceful = !bPeaceful;
    else if (Command == "lethal")
        bLethal = !bLethal;
    else if (!Command.IsNone())
        Action(Command);
}
