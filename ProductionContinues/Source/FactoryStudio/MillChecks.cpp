#include "MillSession.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "JsonObjectConverter.h"

// Invoked explicitly by the editor's -MillChecks path. Keep checks independent of
// the open document, editor selection and any collision already in the map.
bool RunMillChecks(UWorld* World)
{
    int32 Total=0, Failed=0;
    auto Expect=[&](bool Ok, const TCHAR* What)
    {
        ++Total;
        if (!Ok)
        {
            ++Failed;
            UE_LOG(LogTemp,Error,TEXT("MillChecks failed: %s"),What);
        }
    };

    FMillSession S;
    S.bTesting=true;
    S.Example();
    const FMillPlan Sample=S.Plan;
    const auto Issues=S.Issues();
    for (const auto& Issue : Issues)
        UE_LOG(LogTemp,Warning,TEXT("MillChecks sample item %d: %s"),Issue.Id,*Issue.Text);
    Expect(Issues.IsEmpty(),TEXT("Foundry starts with no plan warnings"));
    Expect(S.Current() && S.Current()->H==1200 && S.Rise()==400,TEXT("Tall hall spans three floors"));
    FString Body;
    FMillPlan Copy;
    Expect(FJsonObjectConverter::UStructToJsonObjectString(Sample,Body) &&
           FJsonObjectConverter::JsonObjectStringToUStruct(Body,&Copy,0,0,true) &&
           FMillPlan::StaticStruct()->CompareScriptStruct(&Sample,&Copy,0),
           TEXT("Strict in-memory JSON round trip preserves sample"));
    Expect(FMillSession::ValidKey(TEXT("My foundry-2")) &&
           !FMillSession::ValidKey(TEXT("../Other")) && !FMillSession::ValidKey(TEXT("A\\B")) &&
           !FMillSession::ValidKey(TEXT("")),TEXT("Document name boundaries"));

    auto Draw=[&](const TCHAR* Kind,FIntPoint A,FIntPoint B)
    {
        S.Use(Kind);
        S.Commit(S.NewItem(A,B));
    };
    S.Storey(400);
    Draw(TEXT("Room"),{100,100},{800,800});
    Expect(S.Plan.Items.Num()==Sample.Items.Num(),TEXT("Upper floor cannot occupy open hall volume"));
    S.Blank();
    Expect(!S.Issues().IsEmpty(),TEXT("Empty layout needs player start"));
    Draw(TEXT("Room"),{1200,800},{0,0});
    const int32 Left=S.Selected;
    Expect(S.Current() && S.Current()->X==0 && S.Current()->Y==0 && S.Current()->W==1200 &&
           S.Current()->D==800,TEXT("Reverse drag creates positive room footprint"));
    S.Split(false);
    const int32 Right=S.Selected;
    Expect(S.Plan.Items.Num()==2 && S.Current() && S.Current()->X==600 &&
           S.Current()->W==600 && Right!=Left,TEXT("Vertical split produces two rooms"));
    Draw(TEXT("Door"),{610,400},{610,400});
    const int32 Door=S.Selected;
    Expect(S.Current() && S.Current()->IsOpening() && S.Current()->X==600 &&
           S.Current()->W==0 && S.Current()->Y==320,TEXT("Door snaps to shared wall"));
    const FMillPlan Split=S.Plan;
    Draw(TEXT("Door"),{600,450},{600,450});
    Draw(TEXT("Door"),{300,400},{300,400});
    Draw(TEXT("Room"),{1400,0},{1500,100});
    Draw(TEXT("Stair"),{50,100},{300,100});
    S.Select(Left);
    S.Remove();
    if (S.Current())
    {
        auto Shrink=*S.Current();
        Shrink.W-=50;
        S.Commit(Shrink);
    }
    Expect(FMillPlan::StaticStruct()->CompareScriptStruct(&S.Plan,&Split,0),
           TEXT("Invalid edits and broken shared links leave plan and IDs unchanged"));
    S.Undo();
    Expect(S.Plan.Items.Num()==2 && !S.Plan.Find(Door),TEXT("Rejected edits consume no undo steps"));
    S.Redo();
    Expect(S.Plan.Find(Door)!=nullptr,TEXT("Redo restores shared door"));
    S.Select(Right);
    S.Join();
    Expect(S.Plan.Items.Num()==1 && S.Current() && S.Current()->W==1200 &&
           S.Current()->X==0 && !S.Plan.Find(Door),TEXT("Join removes only the interior boundary and door"));

    S.Stack();
    Expect(S.Z==400 && S.Current() && S.Current()->Z==400 && S.Plan.Items.Num()==2,
           TEXT("Stack uses finished floor height"));
    S.Stack();
    Expect(S.Z==800 && S.Plan.Floors.Contains(800) && S.Plan.Items.Num()==3,
           TEXT("Second stack adds missing floor"));
    S.Undo();
    Expect(S.Z==400 && !S.Plan.Floors.Contains(800) && S.Plan.Items.Num()==2,
           TEXT("Undo restores level, rooms and active storey"));
    S.Storey(-350);
    Expect(S.Rise()==350 && !S.Plan.Floors.IsEmpty() && S.Plan.Floors[0]==-350,
           TEXT("Basement sorts below ground and uses next storey height"));
    S.Storey(100001);
    Expect(S.Z==-350 && !S.Plan.Floors.Contains(100001),TEXT("Out-of-range storey rejected"));
    S.Storey(0);
    Draw(TEXT("Start"),{200,200},{200,200});
    const int32 Start=S.Selected;
    Draw(TEXT("Start"),{350,350},{350,350});
    Expect(S.Current() && S.Selected==Start && S.Current()->X==310 && S.Plan.Items.Num()==3,
           TEXT("Placing a new start relocates the existing one"));
    S.ToggleRoofs();
    Draw(TEXT("Shaft"),{800,400},{1050,650});
    const FMillPlan Cutaway=S.Plan;

    S.Blank();
    Draw(TEXT("Room"),{0,0},{1200,1800});
    const int32 Front=S.Selected;
    Draw(TEXT("Window"),{250,10},{250,10});
    const int32 Window=S.Selected;
    S.Select(Front);
    S.Split(true);
    const int32 Back=S.Selected;
    Draw(TEXT("Gate"),{600,900},{600,900});
    const int32 Gate=S.Selected;
    Expect(S.Current() && S.Current()->Kind==TEXT("Gate") && S.Current()->D==0 &&
           S.Current()->W==320 && S.Current()->Y==900,TEXT("Gate spans a horizontal split"));
    const FMillPlan CrossWall=S.Plan;
    S.Select(Back);
    S.Join();
    Expect(S.Plan.Items.Num()==2 && S.Plan.Find(Window) && !S.Plan.Find(Gate),
           TEXT("Joining rooms preserves the exterior window"));
    S.Stack();
    S.Storey(0);
    Draw(TEXT("Stair"),{200,200},{200,950});
    Expect(S.Current() && S.Current()->Turn==1 && S.Current()->D==750,TEXT("Stair drag towards +Y"));
    Draw(TEXT("Stair"),{800,1500},{800,750});
    Expect(S.Current() && S.Current()->Turn==3 && S.Current()->Y==750,TEXT("Stair drag towards -Y"));
    const FMillPlan Stairs=S.Plan;

    // Sample the transformed component boxes themselves, counting overlaps to
    // catch duplicate slab collision. All test points lie away from seams.
    auto Probe=[&](const FMillPlan& Plan, auto Inspect)
    {
        FActorSpawnParameters Params;
        Params.ObjectFlags=RF_Transient;
        Params.bDeferConstruction=true;
        Params.bCreateActorPackage=false;
        Params.bTemporaryEditorActor=true;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector Origin(50000,0,0);
        auto* Building=World ? World->SpawnActor<AMillBuilding>(Origin,FRotator::ZeroRotator,Params) : nullptr;
        Expect(Building!=nullptr,TEXT("Spawn transient test building"));
        if (!Building) return;
        Building->Plan=Plan;
        Building->FinishSpawning(FTransform(Origin));
        TArray<UBoxComponent*> Boxes;
        Building->GetComponents(Boxes);
        auto Hits=[&](double X,double Y,double Z)
        {
            const FVector Point=Origin+FVector(X,Y,Z);
            int32 Count=0;
            for (const auto* Box : Boxes)
            {
                if (!Box->IsRegistered() || !Box->IsQueryCollisionEnabled() ||
                    Box->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) continue;
                const FVector Local=Box->GetComponentTransform().InverseTransformPosition(Point).GetAbs();
                const FVector Extent=Box->GetUnscaledBoxExtent();
                if (Local.X<Extent.X && Local.Y<Extent.Y && Local.Z<Extent.Z) ++Count;
            }
            return Count;
        };
        Inspect(Hits);
        Expect(World->DestroyActor(Building,false,false),TEXT("Remove test building"));
    };
    Probe(Split,[&](auto Hits)
    {
        for (int32 X : {595,605})
        {
            Expect(Hits(X,400,100)==0 && Hits(X,400,220)==0,TEXT("Door cuts both wall halves"));
            Expect(Hits(X,200,100)==1 && Hits(X,400,300)==1,TEXT("Door sides and header remain solid"));
        }
    });
    Probe(Cutaway,[&](auto Hits)
    {
        Expect(Hits(900,500,-10)==1 && Hits(900,500,390)==0,TEXT("Shaft cuts upper slab only"));
        Expect(Hits(300,300,390)==1 && Hits(300,300,790)==0,TEXT("Cutaway preserves upper floor without roof"));
    });
    Probe(CrossWall,[&](auto Hits)
    {
        Expect(Hits(250,5,50)==1 && Hits(250,5,150)==0 && Hits(250,5,300)==1,
               TEXT("Window has a sill, an opening and a lintel"));
        Expect(Hits(600,895,320)==0 && Hits(600,905,320)==0 && Hits(600,895,370)==1 &&
               Hits(600,905,370)==1,TEXT("Horizontal gate clears both wall halves below header"));
    });
    Probe(Stairs,[&](auto Hits)
    {
        Expect(Hits(300,212,8)==1 && Hits(300,500,390)==0 && Hits(300,875,390)==1,
               TEXT("+Y stair has foot, cut and landing"));
        Expect(Hits(900,1488,8)==1 && Hits(900,1200,390)==0 && Hits(900,825,390)==1,
               TEXT("-Y stair has foot, cut and landing"));
    });
    Probe(Sample,[&](auto Hits)
    {
        for (int32 X : {2395,2405})
        {
            Expect(Hits(X,1160,-300)==0 && Hits(X,800,100)==0 &&
                   Hits(X,800,500)==0 && Hits(X,800,900)==0,TEXT("Shared openings clear on all four levels"));
            Expect(Hits(X,1000,500)==1 && Hits(X,800,710)==1,TEXT("Control room wall remains around gallery door"));
            Expect(Hits(X,800,390)==1 && Hits(X,800,790)==1,TEXT("Single solid floor on both sides of elevated doors"));
        }
        Expect(Hits(1990,800,-10)==1 && Hits(1990,800,100)==0,TEXT("Player start supported and clear"));
        Expect(Hits(800,1025,-330)==0 && Hits(800,1025,-254)==1,TEXT("Vent clear inside with solid top"));
        Expect(Hits(2850,1200,-10)==0 && Hits(3275,1200,-10)==1,TEXT("Basement stair cut and landing"));
        Expect(Hits(3100,600,390)==0 && Hits(2675,600,390)==1,TEXT("Reverse stair cut and landing"));
        Expect(Hits(2850,1200,790)==0 && Hits(3275,1200,790)==1,TEXT("Crane stair cut and landing"));
        Expect(Hits(2612,1200,-392)==1 && Hits(3338,600,8)==1 && Hits(2612,1200,408)==1,
               TEXT("First treads at expected ends of each stair"));
    });
    UE_LOG(LogTemp,Display,TEXT("MillChecks %s (%d checks, %d failed)"),Failed ? TEXT("FAILED") : TEXT("PASSED"),Total,Failed);
    return Failed==0;
}
