#pragma once
#include "CoreMinimal.h"
#include "MillPlan.h"
#include "InputCoreTypes.h"

struct FMillIssue
{
    int32 Id;
    FString Text;
};

struct FMillSession
{
    FMillPlan Plan;
    FString Tool=TEXT("Select"), Message;
    int32 Z=0, Grid=50, Selected=0, Turn=0;
    bool bGhost=false,bDock=true;
    TSet<int32> Picked;
    TArray<FIntPoint> Sketch;
    TOptional<FIntVector> RouteStart;
    int32 RouteLift=0;
    bool Marked(int32 Id) const {return Id&&(Selected==Id||Picked.Contains(Id));}
    bool Multi() const {return Picked.Num()>1;}
    bool Plotting() const {return Tool==TEXT("Polygon")||Tool==TEXT("Route");}
    bool InlineKey(const FKey& Key,bool Ctrl,bool Shift);
    void Choose(int32 Id,bool Add);
    void Group(bool Break);
    void Bulk(FString Action,FIntPoint Delta={0,0});
    void Study();
    bool BeforeReset();
    bool CarriesGroup(const FMillItem& Room) const;
    void Point(FIntPoint P,bool Close=false);
    FIntVector Node(FIntPoint P) const;
    bool RoutePreview(FIntPoint P,TArray<FMillItem>& Items,FString& Reason) const;
    FMillItem Dock(FMillItem Item) const;
    void PolygonPreset(bool UShape);
    void ClearSelection(){Picked.Reset();Sketch.Reset();RouteStart.Reset();}
    bool Transform(FMillPlan& Out,FString Action,FIntPoint Delta,int32& Active,TSet<int32>& Result,FString& Why) const;
    bool bTesting=false;
    FString Document=TEXT("Foundry");
    TFunction<void()> Refresh;
    void Notify(){if(Refresh) Refresh();}
    void Say(FString Text){Message=MoveTemp(Text);Notify();}
    const FMillItem* Current() const { return Plan.Find(Selected); }
    FMillItem NewItem(FIntPoint Start,FIntPoint End) const;
    bool Check(const FMillItem& I,FString& Reason) const;
    void Commit(FMillItem I);
    void Select(int32 Id);
    void Use(FString Kind);
    void Remove();
    void Rotate();
    void Duplicate();
    void Undo();
    void Redo();
    void Storey(int32 At);
    void Stack();
    void Extend(int32 Direction);
    void Widen();
    void Mirror();
    void RemoveLevel();
    void Split(bool bHorizontal);
    void Join();
    void Example();
    void Blank();
    void ToggleRoofs();
    int32 Rise() const;
    TArray<FMillIssue> Issues() const;
    bool Save(const FString& Key,bool bBackup=true) const;
    bool Load(const FString& Key,bool Backup=false);
    void Recover();
    static FString Directory();
    static TArray<FString> Documents();
    static bool ValidKey(const FString& Key);
private:
    struct FState {FMillPlan Data; int32 Level; int32 Selection; TSet<int32> Picked;};
    TArray<FState> Past,Future;
    void Remember();
    void Done(FString Text);
    bool ValidChange(const FMillPlan& Candidate,FString& Reason) const;
    bool Change(FMillPlan Candidate,int32 Id,FString Text);
    void Restore(TArray<FState>& From,TArray<FState>& To);
};
