#include "MillSession.h"
#include "MillPresets.h"
#include "HAL/FileManager.h"
#include "Components/BoxComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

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

    for(const auto& K:MillPresets())for(int32 T=0;T<4;++T)
    {
        S.Blank();S.Use(K.Label);S.Turn=T;
        S.Commit(S.NewItem({-300,900},{-300,900}));
        const auto* R=S.Current();
        bool OK=R&&R->IsRoom()&&S.Plan.Items.Num()==K.Props.Num()+1;
        for(const auto& P:S.Plan.Items)
            if(OK&&!P.IsRoom())OK=P.X>=R->X&&P.Y>=R->Y&&P.Right()<=R->Right()&&P.Bottom()<=R->Bottom()&&P.Top()<=R->Top()-20;
        Expect(OK,TEXT("Furnished preset rotation and containment"));
    }
    S.Example();
    const FString Key=TEXT("_QA-")+FGuid::NewGuid().ToString();
    const bool Written=S.Save(Key,false);
    S.Blank();
    Expect(Written&&S.Load(Key)&&FMillPlan::StaticStruct()->CompareScriptStruct(&Sample,&S.Plan,0),TEXT("Saved plan reloads from disk"));
    if(Written)
    {
        S.Blank();
        Expect(S.Save(Key)&&S.Load(Key,true)&&S.Plan.Items.Num()==Sample.Items.Num(),TEXT("Named backup restores the previous document"));
        IFileManager::Get().Delete(*(FMillSession::Directory()/(Key+TEXT(".json"))));
        IFileManager::Get().Delete(*(FMillSession::Directory()/(Key+TEXT(".json.bak"))));
    }
    // Exercise the real loader with the v2 schema. Old ducts must stay freestanding.
    auto LoadLegacy=[&]()
    {
        TSharedPtr<FJsonObject> Root;
        if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Body),Root)||!Root)return false;
        Root->SetNumberField(TEXT("version"),2);
        for(const auto& Value:Root->GetArrayField(TEXT("items")))
        {
            auto Item=Value->AsObject();
            if(!Item||!Item->HasField(TEXT("bMounted"))||!Item->HasField(TEXT("lift")))return false;
            Item->RemoveField(TEXT("bMounted"));
            Item->RemoveField(TEXT("lift"));
            Item->RemoveField(TEXT("outline"));Item->RemoveField(TEXT("groupId"));
        }
        FString Legacy;
        const FString Path=FMillSession::Directory()/(Key+TEXT("-v2.json"));
        if(!FJsonSerializer::Serialize(Root.ToSharedRef(),TJsonWriterFactory<>::Create(&Legacy))||
           !FFileHelper::SaveStringToFile(Legacy,*Path))return false;
        S.Blank();
        const bool Loaded=S.Load(Key+TEXT("-v2"));
        IFileManager::Get().Delete(*Path);
        return Loaded&&S.Plan.Version==4&&FMillPlan::StaticStruct()->CompareScriptStruct(&Sample,&S.Plan,0);
    };
    Expect(LoadLegacy(),TEXT("Version 2 plans migrate to version 4 without changing the layout"));
    S.Example();
    auto Draw=[&](const TCHAR* Kind,FIntPoint A,FIntPoint B)
    {
        S.Use(Kind);
        S.Commit(S.NewItem(A,B));
    };
    S.Blank();
    Draw(TEXT("Room"),{0,0},{1200,1200});
    S.Extend(0);
    const int32 RightID=S.Selected;
    Expect(S.Plan.Items.Num()==3&&S.Current()&&S.Current()->X==1200,TEXT("Attach creates a neighbour and one opening"));
    if(S.Current()){auto Shrink=*S.Current();Shrink.D=800;S.Commit(Shrink);}
    Expect(S.Plan.Find(RightID)&&S.Plan.Find(RightID)->D==800,TEXT("Shorten one side of linked rooms"));
    S.Select(3);
    if(S.Current())
    {
        auto O=*S.Current();O.Y=620;S.Commit(O);
        Expect(S.Current()->Y==620,TEXT("12/8 m wall: final 20 cm of corner clearance allowed"));
        O.Y=670;S.Commit(O);
        Expect(S.Current()->Y==620,TEXT("12/8 m wall: reject overhanging door"));
        S.Widen();
        Expect(S.Current()->D==760&&S.Current()->Y==20,TEXT("Full span limited to the shorter room"));
    }
    Draw(TEXT("Start"),{400,300},{400,300});
    Draw(TEXT("Room"),{3000,0},{4000,800});
    S.Extend(0);
    Expect(S.Issues().ContainsByPredicate([](const FMillIssue& I){return I.Text.Contains(TEXT("route from start"));}),TEXT("Detached pair of linked rooms needs a path from start"));
    S.Storey(-600);S.RemoveLevel();
    Expect(!S.Plan.Floors.Contains(-600)&&S.Z==0,TEXT("Remove only an empty storey"));
    S.Example();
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
    // Build the fixtures in wall coordinates, independent of the editor's snap calculation.
    // Two 8 m rooms share the line X or Y = 800 on the second storey.
    for(int32 T=0;T<4;++T)
    {
        const bool AlongX=T%2!=0;
        const int32 Inward=T<2 ? 1 : -1;
        S.Blank();
        S.Storey(400);
        Draw(TEXT("Room"),{0,0},{1600,1600});
        S.Split(AlongX);
        auto Mount=[&](const TCHAR* Kind,int32 Centre,int32 Length,int32 Width,int32 Height)
        {
            FMillItem I;
            I.Name=I.Kind=Kind;I.bMounted=true;I.Turn=T;
            I.X=Inward>0 ? 800 : 800-Length;I.Y=Centre-Width/2;I.Z=400;
            I.W=Length;I.D=Width;I.H=Height;
            if(AlongX){Swap(I.X,I.Y);Swap(I.W,I.D);}
            return I;
        };
        auto Vent=Mount(TEXT("Vent"),400,400,150,150);
        Vent.Lift=120;
        auto Ladder=Mount(TEXT("Ladder"),1000,30,80,380);
        FString Reason;
        auto TooTall=Ladder;
        TooTall.H=381;
        Expect(S.Check(Ladder,Reason)&&!S.Check(TooTall,Reason),TEXT("Ladder fits up to the underside of the slab"));
        auto TooHigh=Vent;
        TooHigh.Lift=231;
        Expect(S.Check(Vent,Reason)&&!S.Check(TooHigh,Reason),TEXT("Raised vent must clear the slab"));
        auto BelowFloor=Vent;
        BelowFloor.Lift=-1;
        Expect(!S.Check(BelowFloor,Reason),TEXT("Vent sill cannot extend below its storey"));
        auto Detached=Vent;
        if(AlongX)Detached.Y+=Inward*50;else Detached.X+=Inward*50;
        Expect(!S.Check(Detached,Reason),TEXT("Mounted vent needs a backing wall"));

        const auto Conflict=Mount(TEXT("Ladder"),400,30,80,380);
        const FIntPoint Point=AlongX ? FIntPoint(400,800) : FIntPoint(800,400);
        S.Use(TEXT("Door"));
        const auto Opening=S.NewItem(Point,Point);
        S.Commit(Opening);
        Expect(S.Current()&&S.Current()->IsOpening()&&!S.Check(Vent,Reason)&&!S.Check(Conflict,Reason),
               TEXT("Existing door blocks mounted vent and ladder"));
        S.Remove();
        S.Commit(Ladder);
        auto OnLadder=Opening;
        if(AlongX)OnLadder.X+=600;else OnLadder.Y+=600;
        Expect(!S.Check(OnLadder,Reason),TEXT("Mounted ladder blocks a new door"));
        S.Commit(Vent);
        Expect(S.Plan.Items.Num()==4&&S.Current()&&S.Current()->Kind==TEXT("Vent"),
               TEXT("A ladder and vent can share one wall without extra opening items"));
        Expect(!S.Check(Opening,Reason)&&!S.Check(Conflict,Reason),TEXT("Vent blocks door and ladder at its opening"));
        auto Opposite=Vent;
        Opposite.Turn=(T+2)%4;
        if(AlongX)Opposite.Y-=400*Inward;else Opposite.X-=400*Inward;
        Expect(!S.Check(Opposite,Reason),TEXT("Opposing vents cannot claim the same cut"));
        Probe(S.Plan,[&](auto Hits)
        {
            auto Face=[&](int32 N,int32 U,int32 Z)
            {
                return AlongX ? Hits(U,800+N,Z) : Hits(800+N,U,Z);
            };
            for(int32 N:{-5,5})
            {
                Expect(Face(N,400,521)==0&&Face(N,400,595)==0&&Face(N,400,650)==0,
                       TEXT("Raised vent clears both sides of the shared wall"));
                Expect(Face(N,324,595)==1&&Face(N,476,595)==1&&Face(N,400,510)==1&&Face(N,400,671)==1,
                       TEXT("Wall remains solid beside, above and below the vent"));
                Expect(Face(N,1000,595)==1,TEXT("A mounted ladder never cuts the wall"));
            }
            // Only the far wall half is clear of the duct's own side and top panels.
            Expect(Face(-5*Inward,326,595)==0&&Face(-5*Inward,474,595)==0&&
                   Face(-5*Inward,400,519)==1&&Face(-5*Inward,400,669)==0,
                   TEXT("Vent cut spans the full 150 cm width and height"));
            Expect(Face(200*Inward,400,595)==0&&Face(200*Inward,400,666)==1,
                   TEXT("Duct interior and ceiling follow the raised wall cut"));
            Expect(Face(22*Inward,1000,595)==1&&Face(-22*Inward,1000,595)==0,
                   TEXT("Ladder projects from the selected wall face"));
        });
        if(T!=0||!S.Current()||S.Current()->Kind!=TEXT("Vent"))continue;
        const auto Mounted=S.Plan;
        FMillPlan Reloaded;
        FString Json;
        Expect(FJsonObjectConverter::UStructToJsonObjectString(Mounted,Json)&&
               FJsonObjectConverter::JsonObjectStringToUStruct(Json,&Reloaded,0,0,true)&&
               FMillPlan::StaticStruct()->CompareScriptStruct(&Mounted,&Reloaded,0),
               TEXT("Mounts and vent sill survive a strict JSON round trip"));
        auto Moved=*S.Current();
        Moved.Y+=300;
        S.Commit(Moved);
        Probe(S.Plan,[&](auto Hits)
        {
            for(int32 X:{795,805})
                Expect(Hits(X,400,595)==1&&Hits(X,700,595)==0,TEXT("Moving a vent relocates its cut"));
        });
        S.Remove();
        Probe(S.Plan,[&](auto Hits)
        {
            Expect(Hits(795,700,595)==1&&Hits(805,700,595)==1,TEXT("Deleting a vent seals both wall halves"));
        });
        S.Undo();
        S.Undo();
        Expect(FMillPlan::StaticStruct()->CompareScriptStruct(&Mounted,&S.Plan,0),
               TEXT("Vent move and deletion each consume one undo step"));
        S.Redo();
        S.Redo();
        Vent.bMounted=false;Vent.Lift=0;
        S.Commit(Vent);
        Expect(S.Current()&&S.Current()->Kind==TEXT("Vent")&&!S.Current()->bMounted,
               TEXT("Legacy vent stays freestanding even when flush against a wall"));
        Probe(S.Plan,[&](auto Hits)
        {
            Expect(Hits(795,400,475)==1&&Hits(805,400,475)==1,TEXT("Freestanding vents never cut the wall"));
        });
    }

    S.Blank();
    Draw(TEXT("Room"),{0,0},{1200,1200});
    Draw(TEXT("Partition"),{600,100},{600,1100});
    const int32 Partition=S.Selected;
    FMillItem Port;
    Port.Name=Port.Kind=TEXT("Vent");Port.X=610;Port.Y=325;
    Port.W=400;Port.D=150;Port.H=150;Port.bMounted=true;Port.Lift=75;
    S.Commit(Port);
    Expect(S.Current()&&S.Current()->bMounted,TEXT("Vent accepts a freestanding interior wall"));
    Probe(S.Plan,[&](auto Hits)
    {
        Expect(Hits(605,400,120)==0&&Hits(615,400,120)==0&&Hits(605,400,40)==1&&Hits(605,400,290)==1,
               TEXT("Vent removes only its opening in an interior wall"));
    });
    S.Select(Partition);S.Remove();
    Expect(S.Plan.Find(Partition)!=nullptr,TEXT("Removing the backing partition cannot orphan a vent"));

    FMillSession Large;
    Large.bTesting=true;
    Large.Plan.Floors={-400,0,400,800};
    for(int32 Z:Large.Plan.Floors)for(int32 Y=0;Y<8;++Y)for(int32 X=0;X<8;++X)
    {
        FMillItem Room;
        Room.Name=Room.Kind=TEXT("Room");Room.Id=Large.Plan.NextId++;
        Room.X=X*800;Room.Y=Y*800;Room.Z=Z;Room.W=Room.D=800;Room.H=400;
        Large.Plan.Items.Add(Room);
        if(X)
        {
            FMillItem O;O.Id=Large.Plan.NextId++;O.Name=O.Kind=TEXT("Door");O.X=Room.X;
            O.Y=Room.Y+320;O.Z=Z;O.D=160;O.H=240;Large.Plan.Items.Add(O);
        }
    }
    const double Begin=FPlatformTime::Seconds();
    FString Why;
    bool Valid=true;
    for(const auto& I:Large.Plan.Items)Valid&=Large.Check(I,Why);
    Expect(Valid,TEXT("256 stacked rooms and 224 openings validate"));
    const double Checked=FPlatformTime::Seconds();
    Probe(Large.Plan,[&](auto Hits)
    {
        Expect(Hits(795,400,120)==0&&Hits(805,400,120)==0&&Hits(805,50,120)==1&&
               Hits(500,500,390)==1&&Hits(6350,6350,1190)==1,TEXT("Large plan doors and slabs"));
    });
    const double Built=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("Mill scale 256 rooms / 224 doors, validation %.3f s, geometry probe %.3f s"),
           Checked-Begin,Built-Checked);
    UE_LOG(LogTemp,Display,TEXT("MillChecks %s (%d checks, %d failed)"),Failed ? TEXT("FAILED") : TEXT("PASSED"),Total,Failed);
    return Failed==0;
}
