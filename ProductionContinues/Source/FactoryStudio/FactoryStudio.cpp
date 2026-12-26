#include "Modules/ModuleManager.h"
#include "SMillStudio.h"
#include "SMillCanvas.h"
#include "SMillOrbit.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "ImageUtils.h"
#include "PlayInEditorDataTypes.h"
#include "ToolMenus.h"
#include "Widgets/SWindow.h"

bool RunMillChecks(UWorld*);
bool RunMillDuctChecks(UWorld*);
bool RunMillLayoutChecks(UWorld*);

class FFactoryStudioModule final : public IModuleInterface
{
    TWeakPtr<SWindow> Window;
    TWeakPtr<SMillStudio> Studio;
    TSharedPtr<FMillSession> Session;
    TWeakObjectPtr<UWorld> Scratch;
    TWeakObjectPtr<AMillBuilding> Previous;
    FTSTicker::FDelegateHandle Timer;
    int32 Phase=0;
    uint64 ChangedView=0;
    bool Testing=false,Passed=true,Playing=false,LoopTest=false;
    double Deadline=0;
    int32 Waypoint=0;
    bool CapturedLane=false;
    double LegStart=0;
    void CaptureWalk(UWorld* PIE,const TCHAR* File)
    {
        if(auto* Client=PIE->GetGameViewport();Client&&Client->Viewport)
        {
            auto* View=Client->Viewport;
            TArray<FColor> Pixels;
            if(View->ReadPixels(Pixels))Snapshot(File,Pixels,View->GetSizeXY().X,View->GetSizeXY().Y);
        }
    }
    bool Route(UWorld* PIE,APlayerController* PC,APawn* Pawn)
    {
        // Use the real pawn's movement input. No teleporting between test stations.
        static const FVector Points[]={
            {3440,800,0},{3440,1200,0},{2530,1200,-400},{2180,1160,-400},
            {2510,1200,-400},{3440,1200,0},{3440,600,0},{2530,600,400},
            {2510,800,400},{2170,800,400},{2510,800,400},{2510,1200,400},
            {3440,1200,800},{3440,800,800},{1780,800,800}};
        // Through the north doors to the console, between the baffles and back.
        // Reverse the trip too, to catch one-way blockages.
        static const FVector StudyPoints[]={
            {1800,120,0},{1750,250,0},{1740,650,0},{1390,650,0},{1390,410,0},
            {1170,410,0},{1170,560,0},{890,560,0},{830,700,0},{580,700,0},{540,650,0},{200,650,0},
            {540,650,0},{580,700,0},{830,700,0},{890,560,0},{1170,560,0},{1170,410,0},
            {1390,410,0},{1390,650,0},{1740,650,0},{1740,250,0},{1780,120,0},{200,120,0}};
        const FVector Pos=Pawn->GetActorLocation();
        const double Time=PIE->GetTimeSeconds();
        if(LegStart==0)
        {
            Passed&=FVector::Dist(Pos,LoopTest?FVector(200,120,100):FVector(1990,800,100))<80;
            CaptureWalk(PIE,LoopTest?TEXT("FactoryLoopWalk.png"):TEXT("FactoryWalk.png"));LegStart=Time;
        }
        const FVector Delta=(LoopTest?StudyPoints[Waypoint]:Points[Waypoint])-Pos;
        PC->SetControlRotation(FRotator(-10,Delta.Rotation().Yaw,0));
        if(LoopTest && Waypoint==0 && Pos.X>500 && !CapturedLane)
        {
            CaptureWalk(PIE,TEXT("FactoryLane.png"));CapturedLane=true;
        }
        if(Delta.Size2D()<(LoopTest?18:32) && FMath::Abs(Delta.Z+98)<40)
        {
            UE_LOG(LogTemp,Display,TEXT("Mill walk %d: %s"),Waypoint,*Pos.ToString());
            if(LoopTest)
            {
                if(Waypoint==4)CaptureWalk(PIE,TEXT("FactoryReturn.png"));
                LegStart=Time;return ++Waypoint<UE_ARRAY_COUNT(StudyPoints);
            }
            if(Waypoint==3)CaptureWalk(PIE,TEXT("FactoryBasement.png"));
            if(Waypoint==9)CaptureWalk(PIE,TEXT("FactoryGallery.png"));
            if(Waypoint==14)CaptureWalk(PIE,TEXT("FactoryBridge.png"));
            LegStart=Time;
            return ++Waypoint<UE_ARRAY_COUNT(Points);
        }
        if(Time-LegStart>9.)
        {
            UE_LOG(LogTemp,Error,TEXT("Mill walk blocked at point %d: %s"),Waypoint,*Pos.ToString());
            CaptureWalk(PIE,TEXT("FactoryBlocked.png"));
            Passed=false;return false;
        }
        Pawn->AddMovementInput(Delta.GetSafeNormal2D(),1.f,true);
        return true;
    }

    static UWorld* World(){return GEditor?GEditor->GetEditorWorldContext().World():nullptr;}
    static bool Template(UWorld* W){return W&&W->GetPackage()->GetName()==TEXT("/Game/FactoryBlockout");}
    void Open()
    {
        if(auto Win=Window.Pin())
        {
            if(Win->IsWindowMinimized())Win->Restore();
            Win->ShowWindow();Win->BringToFront(true);return;
        }
        if(!Session)
        {
            Session=MakeShared<FMillSession>();
            if(Testing){Session->bTesting=true;if(LoopTest)Session->Study();else Session->Example();}
            else Session->Recover();
        }
        auto Body=SNew(SMillStudio).Session(Session).Build([this](bool Play){Generate(Play);});
        auto Win=SNew(SWindow).Title(FText::FromString(TEXT("THALOS One   /   Factory Builder 0.3")))
            .ClientSize(FVector2D(1380,860)).MinWidth(990).MinHeight(620)
            .SupportsMaximize(true).SupportsMinimize(true).IsInitiallyMaximized(!Testing)[Body];
        Studio=Body;Window=Win;
        FSlateApplication::Get().AddWindow(Win);
        UE_LOG(LogTemp,Display,TEXT("Factory Studio ready: %d items"),Session->Plan.Items.Num());
    }
    void Register()
    {
        FToolMenuOwnerScoped Owner(this);
        auto* Menu=UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
        Menu->FindOrAddSection(TEXT("FactoryPlanning")).AddMenuEntry(TEXT("FactoryStudio"),
            FText::FromString(TEXT("Factory Studio")),FText::FromString(TEXT("Open the floor plan editor")),
            FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FFactoryStudioModule::Open)));
    }
    bool Prepare()
    {
        UWorld* W=World();
        if(!W||GEditor->PlayWorld||GEditor->IsPlaySessionRequestQueued())return false;
        if(Scratch.Get()==W)return true;
        if(!Template(W)||W->GetPackage()->IsDirty())
        {
            Session->Say(TEXT("Open a clean FactoryBlockout map to preview. Save your current work first."));
            return false;
        }
        // Never edit the original template or an arbitrary open map. Only remove demo actors
        // in a new untitled world deliberately loaded from the project template.
        const FString File=FPackageName::LongPackageNameToFilename(TEXT("/Game/FactoryBlockout"),FPackageName::GetMapPackageExtension());
        if(!FEditorFileUtils::LoadMap(File,true,false)||!World()||Template(World())||
            !World()->GetPackage()->HasAnyPackageFlags(PKG_NewlyCreated))
        {
            Session->Say(TEXT("Could not make a safe working copy. Original level protected."));return false;
        }
        W=World();
        TArray<AActor*> Examples;
        for(TActorIterator<AFactoryAssembly> It(W);It;++It) Examples.Add(*It);
        for(auto* A:Examples)W->EditorDestroyActor(A,false);
        Scratch=W;
        return true;
    }
    bool Generate(bool Play)
    {
        if(!Session)return false;
        const auto& Plan=Session->Plan;
        const auto* Start=Plan.Items.FindByPredicate([](const auto& I){return I.Kind==TEXT("Start");});
        if(!Plan.Items.ContainsByPredicate([](const auto& I){return I.IsRoom();}))
        {Session->Say(TEXT("Draw a room before building."));return false;}
        if(Play&&!Start){Session->Use(TEXT("Start"));return false;}
        if(!Prepare())return false;
        UWorld* W=World();
        FActorSpawnParameters Params;
        Params.bDeferConstruction=true;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Building=W->SpawnActor<AMillBuilding>(FVector::ZeroVector,FRotator::ZeroRotator,Params);
        if(!Building){Session->Say(TEXT("Could not create the building."));return false;}
        Building->Plan=Plan;
        Building->FinishSpawning(FTransform::Identity);
        if(Previous.IsValid()&&Previous->GetWorld()==W) W->EditorDestroyActor(Previous.Get(),false);
        Previous=Building;
        Building->SetActorLabel(TEXT("Factory plan  /  Generated"));
        if(Start)
        {
            const FVector Location(Start->X+Start->W*.5,Start->Y+Start->D*.5,Start->Z+100);
            const FRotator Rotation(0,Start->Turn*90,0);
            for(TActorIterator<APlayerStart> It(W);It;++It)
                It->SetActorLocationAndRotation(Location,Rotation,false,nullptr,ETeleportType::TeleportPhysics);
        }
        FBox Bounds=Building->GetComponentsBoundingBox(true);
        GEditor->MoveViewportCamerasToBox(Bounds,false);
        GEditor->RedrawLevelEditingViewports();
        W->MarkPackageDirty();
        UE_LOG(LogTemp,Display,TEXT("Factory Studio generated %d items in %s"),Plan.Items.Num(),*W->GetPackage()->GetName());
        if(auto Win=Window.Pin()) Win->Minimize();
        if(Play)
        {
            FRequestPlaySessionParams Request;
            Playing=true;
            GEditor->RequestPlaySession(Request);
        }
        return true;
    }
    void End(bool)
    {
        if(Playing)
        {
            Playing=false;
            if(auto Win=Window.Pin()){Win->Restore();Win->BringToFront(true);}
        }
    }
    void Snapshot(const TCHAR* Filename,TArray<FColor>& Pixels,int32 Width,int32 Height)
    {
        if(Pixels.IsEmpty()||Width<=0||Height<=0||Pixels.Num()!=Width*Height)return;
        for(auto& Pixel:Pixels)Pixel.A=255;
        TArray64<uint8> Encoded;
        FImageUtils::PNGCompressImageArray(Width,Height,Pixels,Encoded);
        FFileHelper::SaveArrayToFile(Encoded,*(FPaths::ProjectSavedDir()/Filename));
    }
    bool Run(float)
    {
        if(FPlatformTime::Seconds()>Deadline)
        {
            UE_LOG(LogTemp,Error,TEXT("Factory Studio startup timeout in phase %d"),Phase);
            if(Testing)FPlatformMisc::RequestExitWithStatus(false,1);
            return false;
        }
        if(!GIsRunning || !World() || !FSlateApplication::IsInitialized())return true;
        switch(Phase)
        {
        case 0:
            if(!Template(World()))return true;
            Open();ChangedView=GFrameCounter;Phase=LoopTest?7:1;
            return Testing;
        case 7:
            if(GFrameCounter<ChangedView+12)return true;
            if(auto UI=Studio.Pin())
            {
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryLoop.png"),Pixels,Size.X,Size.Y);
                else Passed=false;
                UI->SwitchView(true);ChangedView=GFrameCounter;Phase=8;return true;
            }
            Passed=false;Phase=3;return true;
        case 8:
            if(GFrameCounter<ChangedView+10)return true;
            if(auto UI=Studio.Pin())
            {
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryLoop3D.png"),Pixels,Size.X,Size.Y);
                else Passed=false;
                if(Generate(true)){Phase=2;return true;}
            }
            Passed=false;Phase=3;return true;
        case 1:
            if(GFrameCounter<12)return true;
            if(auto UI=Studio.Pin())
            {
                if(UI->GetCachedGeometry().GetLocalSize().X<100)return true;
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryStudio.png"),Pixels,Size.X,Size.Y);
                Passed=UI->Canvas->TestGestures();
                UI->SwitchView(true);
                ChangedView=GFrameCounter;Phase=4;return true;
            }
            Passed=false;Phase=3;return true;
        case 4:
            if(GFrameCounter<ChangedView+6)return true;
            if(auto UI=Studio.Pin())
            {
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryOrbit.png"),Pixels,Size.X,Size.Y);
                Passed&=UI->Orbit->TestGestures();
                UI->ToggleControls();
                ChangedView=GFrameCounter;Phase=5;return true;
            }
            Passed=false;Phase=3;return true;
        case 5:
            if(GFrameCounter<ChangedView+5)return true;
            if(auto UI=Studio.Pin())
            {
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryControls.png"),Pixels,Size.X,Size.Y);
                UI->ToggleControls();
                ChangedView=GFrameCounter;Phase=6;return true;
            }
            Passed=false;Phase=3;return true;
        case 6:
            if(GFrameCounter<ChangedView+5)return true;
            if(auto UI=Studio.Pin())
            {
                TArray<FColor> Pixels;FIntVector Size(0);
                if(FSlateApplication::Get().TakeScreenshot(UI.ToSharedRef(),Pixels,Size))
                    Snapshot(TEXT("FactoryMount.png"),Pixels,Size.X,Size.Y);
                UI->SwitchView(false);
                Session->Example();
                // Put both fixtures beside the shared gate for the actual PIE walk.
                FMillItem Ladder;
                Ladder.Name=Ladder.Kind=TEXT("Ladder");Ladder.X=2370;Ladder.Y=480;
                Ladder.W=30;Ladder.D=80;Ladder.H=380;Ladder.Turn=2;Ladder.bMounted=true;
                Session->Commit(Ladder);
                auto Vent=Ladder;
                Vent.Name=Vent.Kind=TEXT("Vent");Vent.X=2100;Vent.Y=1100;
                Vent.W=300;Vent.D=150;Vent.H=150;Vent.Lift=75;
                Session->Commit(Vent);
                Passed&=Session->Current()&&Session->Current()->Kind==TEXT("Vent")&&Session->Current()->bMounted;
            }
            else Passed=false;
            Passed&=RunMillChecks(World());
            Passed&=RunMillDuctChecks(World());
            Passed&=RunMillLayoutChecks(World());
            if(!Generate(true)){UE_LOG(LogTemp,Error,TEXT("Mill preview failed: %s"),*Session->Message);Phase=3;Passed=false;}
            else Phase=2;
            return true;
        case 2:
            if(UWorld* PIE=GEditor->PlayWorld)
            {
                if(!PIE->HasBegunPlay()||PIE->GetTimeSeconds()<2.f)return true;
                auto* PC=PIE->GetFirstPlayerController();
                APawn* Pawn=PC?PC->GetPawn():nullptr;
                if(!Pawn)Passed=false;
                else if(Route(PIE,PC,Pawn))return true;
                GEditor->RequestEndPlayMap();++Phase;
            }
            return true;
        default:
            if(GEditor->PlayWorld)return true;
            if(Scratch.IsValid())Scratch->GetPackage()->SetDirtyFlag(false);
            UE_LOG(LogTemp,Display,TEXT("Factory Studio integration %s"),Passed?TEXT("PASSED"):TEXT("FAILED"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);return false;
        }
    }
public:
    void StartupModule() override
    {
        if(!GIsEditor||IsRunningCommandlet())return;
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FFactoryStudioModule::Register));
        FEditorDelegates::EndPIE.AddRaw(this,&FFactoryStudioModule::End);
        Testing=FParse::Param(FCommandLine::Get(),TEXT("MillChecks"));
        LoopTest=Testing&&FParse::Param(FCommandLine::Get(),TEXT("MillLoop"));
        if(Testing||FParse::Param(FCommandLine::Get(),TEXT("MillStudio")))
        {
            Deadline=FPlatformTime::Seconds()+180;
            Timer=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FFactoryStudioModule::Run),Testing?0.f:.75f);
        }
    }
    void ShutdownModule() override
    {
        if(Timer.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(Timer);
        FEditorDelegates::EndPIE.RemoveAll(this);
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        if(auto Win=Window.Pin())Win->RequestDestroyWindow();
    }
};
IMPLEMENT_MODULE(FFactoryStudioModule, FactoryStudio)
