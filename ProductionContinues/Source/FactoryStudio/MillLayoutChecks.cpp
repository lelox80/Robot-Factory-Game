#include "MillSession.h"
#include "MillShape.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

bool RunMillLayoutChecks(UWorld* World)
{
    int32 Count=0,Failed=0;
    auto Expect=[&](bool Ok,const TCHAR* What)
    {
        ++Count;
        if(!Ok)
        {
            ++Failed;
            UE_LOG(LogTemp,Error,TEXT("MillLayoutChecks failed: %s"),What);
        }
    };
    FMillSession S;
    S.bTesting=true;
    auto Same=[&](const FMillPlan& Before)
    {
        return FMillPlan::StaticStruct()->CompareScriptStruct(&Before,&S.Plan,0);
    };
    auto Draw=[&](const TCHAR* Kind,FIntPoint A,FIntPoint B)
    {
        S.Use(Kind);
        S.Commit(S.NewItem(A,B));
        return S.Selected;
    };
    auto Sketch=[&](const TArray<FIntPoint>& Points)
    {
        S.Use(TEXT("Polygon"));
        for(const auto& P:Points)S.Point(P);
        S.Point(Points[0]);
    };
    auto Shape=[&](int32 Sides,int32 Area)
    {
        const auto* R=S.Current();
        return R&&R->Polygon()&&R->Sides()==Sides&&MillShape::Valid(*R)&&MillShape::Area(*R)==Area;
    };

    // A crossing with nonzero signed area must fail without consuming an ID.
    const auto Empty=S.Plan;
    Sketch({{0,0},{1000,800},{0,800},{600,0}});
    Expect(Same(Empty)&&S.Sketch.Num()==4,TEXT("Crossing edges leave the plan untouched and the sketch editable"));
    S.InlineKey(EKeys::BackSpace,false,false);
    S.Point({0,0});
    Expect(Shape(3,400000)&&S.Sketch.IsEmpty(),TEXT("Remove the crossing corner and close the triangle"));
    S.Undo();
    Expect(Same(Empty),TEXT("A corrected sketch is a single undo step"));

    S.PolygonPreset(false);
    Expect(Shape(6,780000),TEXT("L preset creates a six-corner room"));
    S.PolygonPreset(true);
    Expect(S.Plan.Items.Num()==2&&Shape(8,880000),TEXT("U preset fits beside the L without overlap"));
    S.Blank();
    Sketch({{0,0},{1200,0},{1200,400},{400,400},{400,1000},{0,1000}});
    Expect(Shape(6,720000),TEXT("L room keeps both arms and excludes the recess"));
    S.Use(TEXT("Door"));
    FString Why;
    const auto Door=S.NewItem({410,700},{410,700});
    auto Phantom=Door;
    Phantom.X=1200;
    Expect(!S.Check(Phantom,Why),TEXT("No opening on the absent part of a bounding edge"));
    S.Commit(Door);
    Expect(S.Current()&&S.Current()->IsOpening()&&Door.X==400&&Door.W==0&&Door.Y==620&&Door.D==160,
           TEXT("Door snaps to the vertical inside edge of the L"));

    // Sample the generated pawn collision, away from seams and other scene actors.
    FActorSpawnParameters Params;
    Params.ObjectFlags=RF_Transient;
    Params.bDeferConstruction=true;
    Params.bCreateActorPackage=false;
    Params.bTemporaryEditorActor=true;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Origin(55000,0,0);
    auto* Building=World?World->SpawnActor<AMillBuilding>(Origin,FRotator::ZeroRotator,Params):nullptr;
    Expect(Building!=nullptr,TEXT("Spawn transient L room"));
    if(Building)
    {
        Building->Plan=S.Plan;
        Building->FinishSpawning(FTransform(Origin));
        TArray<UBoxComponent*> Boxes;
        Building->GetComponents(Boxes);
        auto Hits=[&](int32 X,int32 Y,int32 Z)
        {
            const FVector P=Origin+FVector(X,Y,Z);
            int32 Total=0;
            for(const auto* Box:Boxes)
            {
                if(!Box->IsRegistered()||!Box->IsQueryCollisionEnabled()||
                   Box->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)continue;
                const FVector Local=Box->GetComponentTransform().InverseTransformPosition(P).GetAbs();
                const FVector Extent=Box->GetUnscaledBoxExtent();
                if(Local.X<Extent.X&&Local.Y<Extent.Y&&Local.Z<Extent.Z)++Total;
            }
            return Total;
        };
        for(int32 Z:{-10,390})
            Expect(Hits(200,700,Z)==1&&Hits(900,200,Z)==1&&Hits(900,700,Z)==0,
                   TEXT("L floor and roof each cover the arms exactly once and leave the recess open"));
        Expect(Hits(395,700,110)==0&&Hits(395,700,310)==1&&Hits(395,550,110)==1,
               TEXT("Inside door has a clear opening, solid header and jamb"));
        Expect(Hits(900,395,110)==1&&Hits(900,405,110)==0&&Hits(1195,700,110)==0,
               TEXT("Inside wall faces inward without a phantom outside wall"));
        Expect(World->DestroyActor(Building,false,false),TEXT("Remove transient L room"));
    }
    S.Use(TEXT("Room"));
    const auto Inset=S.NewItem({400,400},{800,1000});
    auto Overlap=Inset;
    --Overlap.X;
    Expect(S.Check(Inset,Why)&&!S.Check(Overlap,Why),TEXT("Room fits in the recess but cannot overlap by one centimetre"));
    S.Commit(Inset);
    Draw(TEXT("Start"),{150,700},{150,700});
    Expect(S.Plan.Items.Num()==4&&S.Issues().IsEmpty(),TEXT("Inside door connects the inset room to the start"));

    S.Blank();
    Sketch({{-600,-400},{-600,600},{-200,600},{-200,0},{200,0},{200,600},{600,600},{600,-400}});
    Expect(Shape(8,960000),TEXT("Reverse winding at a negative origin produces a valid U"));
    if(const auto* U=S.Current())
    {
        const auto Label=MillShape::Label(*U);
        Expect(!MillShape::Contains(*U,0,100)&&MillShape::Contains(*U,Label.X,Label.Y),
               TEXT("U label avoids the empty centre"));
        auto Bridge=Inset;
        Bridge.X=-400;Bridge.Y=100;Bridge.W=800;Bridge.D=200;
        Expect(!MillShape::Encloses(*U,Bridge),TEXT("Corners in both arms cannot support a span across the void"));
    }
    S.Blank();
    Sketch({{0,0},{1200,0},{1200,800},{600,400},{0,800}});
    Expect(Shape(5,720000),TEXT("Concave diagonal room retains its V-shaped cutout"));
    if(const auto* R=S.Current())
    {
        TArray<FIntRect> Parts;
        Expect(!MillShape::Rectangles(*R,Parts)&&MillShape::Triangles(*R).Num()==3&&
               MillShape::Contains(*R,150,600)&&!MillShape::Contains(*R,600,600),
               TEXT("Diagonal walls use triangulation and exclude the cutout"));
    }

    auto* Diagonal=World?World->SpawnActor<AMillBuilding>(Origin,FRotator::ZeroRotator,Params):nullptr;
    Expect(Diagonal!=nullptr,TEXT("Spawn diagonal collision test"));
    if(Diagonal)
    {
        Diagonal->Plan=S.Plan;
        Diagonal->FinishSpawning(FTransform(Origin));
        auto FloorAt=[&](int32 X,int32 Y)
        {
            FHitResult Hit;
            const auto P=Origin+FVector(X,Y,0);
            return World->LineTraceSingleByChannel(Hit,P+FVector(0,0,60),P-FVector(0,0,60),ECC_Pawn)
                &&Hit.GetActor()==Diagonal&&FMath::Abs(Hit.ImpactPoint.Z)<1;
        };
        Expect(FloorAt(150,600)&&FloorAt(1040,575)&&!FloorAt(600,600),
            TEXT("Diagonal floor collision supports both arms but leaves the V open"));
        World->DestroyActor(Diagonal,false,false);
    }

    const int32 A=Draw(TEXT("Locker"),{150,100},{150,100});
    const int32 B=Draw(TEXT("Desk"),{400,150},{400,150});
    auto Pair=[&](int32 Left,int32 Right)
    {
        return S.Multi()&&S.Picked.Num()==2&&S.Picked.Contains(Left)&&S.Picked.Contains(Right);
    };
    S.Choose(A,true);
    Expect(Pair(A,B),TEXT("Adding to a single selection retains the original item"));
    S.Group(false);
    S.Select(0);S.Select(B);
    Expect(Pair(A,B),TEXT("Selecting either saved member selects the group"));
    const auto Grouped=S.Plan;
    S.Bulk(TEXT("Move"),{100,100});
    auto Offset=[&](int32 Id)
    {
        const auto* Old=Grouped.Find(Id);
        const auto* Now=S.Plan.Find(Id);
        return Old&&Now&&Now->X==Old->X+100&&Now->Y==Old->Y+100;
    };
    Expect(Offset(A)&&Offset(B),TEXT("Move translates both props by the same vector"));
    const auto Moved=S.Plan;
    S.Undo();
    Expect(Same(Grouped)&&Pair(A,B),TEXT("Undo group move restores positions and selection together"));
    S.Redo();
    Expect(Same(Moved)&&Pair(A,B),TEXT("Redo group move restores selection"));
    S.Duplicate();
    int32 C=0,D=0;
    for(const auto& I:S.Plan.Items)
    {
        if(I.Kind==TEXT("Locker")&&I.Id!=A)C=I.Id;
        if(I.Kind==TEXT("Desk")&&I.Id!=B)D=I.Id;
    }
    Expect(S.Plan.Items.Num()==Moved.Items.Num()+2&&Pair(C,D),TEXT("Copy selects only the two new props"));
    const auto Copied=S.Plan;
    const auto* Locker=Copied.Find(A);
    const auto* Desk=Copied.Find(B);
    const auto* NewLocker=Copied.Find(C);
    const auto* NewDesk=Copied.Find(D);
    if(Locker&&Desk&&NewLocker&&NewDesk)
    {
        Expect(NewLocker->GroupId&&NewLocker->GroupId==NewDesk->GroupId&&NewLocker->GroupId!=Locker->GroupId&&
               NewLocker->X!=Locker->X&&NewDesk->X-NewLocker->X==Desk->X-Locker->X&&
               NewDesk->Y-NewLocker->Y==Desk->Y-Locker->Y,TEXT("Copies keep spacing and have their own group"));
        S.Undo();
        Expect(Same(Moved)&&Pair(A,B),TEXT("Undo copy removes both additions and restores the original selection"));
        S.Redo();
        Expect(Same(Copied)&&Pair(C,D),TEXT("Redo copy restores IDs and picks the copies"));
        S.Mirror();
        Expect(S.Plan.Find(C)&&S.Plan.Find(D)&&S.Plan.Find(C)->X>S.Plan.Find(D)->X,
               TEXT("Mirror swaps left and right within the selected group"));
        S.Mirror();
        Expect(Same(Copied),TEXT("Mirroring twice restores every position and orientation"));

        const FString Key=TEXT("_Layout-")+FGuid::NewGuid().ToString();
        const bool Written=S.Save(Key,false);
        S.Blank();
        Expect(Written&&S.Load(Key)&&Same(Copied),TEXT("Save and reload preserve polygon corners, IDs and both groups"));
        if(Written)Expect(IFileManager::Get().Delete(*(FMillSession::Directory()/(Key+TEXT(".json")))),
                          TEXT("Remove temporary layout plan"));
        S.Select(C);
        Expect(Pair(C,D),TEXT("Reloaded copies remain independent of original props"));
        S.Remove();
        Expect(!S.Plan.Find(C)&&!S.Plan.Find(D)&&S.Plan.Find(A)&&S.Plan.Find(B),TEXT("Delete affects only the copied group"));
        S.Undo();
        Expect(Same(Copied)&&Pair(C,D),TEXT("Undo group deletion restores both objects"));
        S.Group(true);
        S.Select(C);
        Expect(!S.Multi()&&S.Current()&&!S.Current()->GroupId&&S.Plan.Find(D)&&!S.Plan.Find(D)->GroupId,
               TEXT("Ungroup releases both copies"));
        S.Select(A);
        Expect(Pair(A,B),TEXT("Original group survives edits to the copy"));
    }

    S.Blank();
    Draw(TEXT("Room"),{0,0},{800,600});
    S.Use(TEXT("Room"));
    auto Near=S.NewItem({825,20},{1625,620});
    const auto Snapped=S.Dock(Near);
    Expect(Snapped.X==800&&Snapped.Y==0&&Snapped.W==800&&Snapped.D==600,TEXT("Near room snaps flush without resizing"));
    S.bDock=false;
    Expect(S.Dock(Near).X==825&&S.Dock(Near).Y==20,TEXT("Dock toggle preserves the free position"));
    S.bDock=true;
    Near.Z=400;
    Expect(S.Dock(Near).X==825,TEXT("Rooms on other floors do not attract the cursor"));
    S.Blank();
    Draw(TEXT("Belt"),{0,100},{600,100});
    S.Use(TEXT("Belt"));
    const auto Belt=S.Dock(S.NewItem({625,120},{1025,120}));
    Expect(Belt.X==600&&Belt.Y==100&&Belt.W==400,TEXT("Conveyor endpoints share a centreline after docking"));
    S.Blank();
    Draw(TEXT("Belt"),{100,0},{100,600});
    S.Use(TEXT("Belt"));
    const auto Reverse=S.Dock(S.NewItem({120,1025},{120,625}));
    Expect(Reverse.X==100&&Reverse.Y==600&&Reverse.Turn==3,TEXT("Vertical belt docks without reversing travel"));

    S.Blank();
    const int32 Host=Draw(TEXT("Room"),{0,0},{1200,1200});
    S.Use(TEXT("Route"));S.RouteLift=100;
    S.Point({250,250});S.Point({750,750});
    const auto Routed=S.Plan;
    Expect(Routed.Items.Num()==3&&Routed.Items.Last().Lift==100,TEXT("Raised route inside a room"));
    S.Select(Host);
    S.Rotate();S.Rotate();S.Rotate();S.Rotate();
    Expect(Same(Routed),TEXT("Four rotations retain both duct axes and sill"));
    S.Mirror();S.Mirror();
    Expect(Same(Routed),TEXT("Room reflection does not turn a duct into a riser"));
    S.Duplicate();
    Expect(S.Plan.Items.Num()==6&&S.Plan.Items.Last().GroupId!=Routed.Items.Last().GroupId,
           TEXT("Copied room ducts keep independent groups"));
    S.Select(S.Plan.Items.Last().Id);
    Expect(S.Picked.Num()==2,TEXT("Select just the new bend"));
    S.Blank();S.RouteLift=0;
    Draw(TEXT("Press"),{900,300},{1250,600});
    S.Use(TEXT("Route"));S.Point({200,450});S.Point({600,450});
    const auto Clear=S.Plan;
    S.Select(Clear.Items.Last().Id);
    if(auto* Run=S.Current())
    {
        auto Blocked=*Run;Blocked.X+=600;
        S.Commit(Blocked);
        Expect(Clear.Items.Num()==2&&Same(Clear),TEXT("Moving a duct inside a machine is rejected"));
    }
    S.Blank();S.Use(TEXT("Route"));S.Point({0,0});S.Storey(400);S.Point({700,500});
    S.InlineKey(EKeys::A,true,false);
    Expect(S.Picked.Num()>=3&&S.Picked.Num()==S.Plan.Items.Num(),TEXT("Floor selection preserves connected riser groups"));
    const auto BeforeStudy=S.Plan;
    S.Study();
    int32 Rooms=0,Starts=0,Doors=0;
    TSet<FIntPoint> Passages;
    for(const auto& I:S.Plan.Items)
    {
        if(I.IsRoom())++Rooms;
        if(I.Kind==TEXT("Start"))++Starts;
        if(I.Kind==TEXT("Door"))
        {
            ++Doors;
            if(!I.W&&I.Z==0)Passages.Add(FIntPoint(I.X,I.Y+I.D/2));
        }
    }
    Expect(Rooms==3&&Starts==1&&Doors==4,TEXT("Loop study loads three rooms, four doors and one start"));
    for(int32 X:{400,1600})
        Expect(Passages.Contains(FIntPoint(X,120))&&Passages.Contains(FIntPoint(X,650)),
               TEXT("Loop study has a direct and service route through each shared wall"));
    Expect(S.Issues().IsEmpty(),TEXT("Loop study has no support, clearance or reachability warnings"));
    S.Undo();
    Expect(Same(BeforeStudy),TEXT("Undo study restores the previous document layout"));
    UE_LOG(LogTemp,Display,TEXT("MillLayoutChecks %s (%d checks, %d failed)"),Failed?TEXT("FAILED"):TEXT("PASSED"),Count,Failed);
    return Failed==0;
}
