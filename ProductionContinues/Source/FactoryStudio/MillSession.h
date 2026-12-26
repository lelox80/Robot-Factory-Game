#pragma once
#include "CoreMinimal.h"
#include "MillPlan.h"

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
    bool bGhost=false;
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
    struct FState {FMillPlan Data; int32 Level; int32 Selection;};
    TArray<FState> Past,Future;
    void Remember();
    void Done(FString Text);
    bool ValidChange(const FMillPlan& Candidate,FString& Reason) const;
    bool Change(FMillPlan Candidate,int32 Id,FString Text);
    void Restore(TArray<FState>& From,TArray<FState>& To);
};
