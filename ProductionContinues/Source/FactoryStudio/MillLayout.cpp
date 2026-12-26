#include "MillSession.h"
#include "MillShape.h"
#include "MillDucts.h"
#include "Algo/Reverse.h"

void FMillSession::Choose(int32 Id,bool Add)
{
    if(!Id){Select(0);return;}
    if(!Add)
    {
        if(Multi()&&Picked.Contains(Id)){Selected=Id;Notify();return;}
        Select(Id);return;
    }
    const auto* Target=Plan.Find(Id);
    if(!Target)return;
    if(Selected)Picked.Add(Selected);
    const bool RemoveIt=Picked.Contains(Id);
    for(const auto& I:Plan.Items)if(I.Id==Id||(I.GroupId&&I.GroupId==Target->GroupId))
    {
        if(RemoveIt)Picked.Remove(I.Id);else Picked.Add(I.Id);
    }
    Selected=RemoveIt?(Picked.IsEmpty()?0:*Picked.CreateConstIterator()):Id;
    Tool=TEXT("Select");
    Say(FString::Printf(TEXT("%d selected. Ctrl+click toggles. Ctrl+G groups. Ctrl+D copies."),Picked.Num()));
}
void FMillSession::Group(bool Break)
{
    if(!Multi()&&(!Break||!Current()||!Current()->GroupId))return;
    Remember();
    const int32 Tag=Break?0:Selected;
    for(auto& I:Plan.Items)if(Marked(I.Id))I.GroupId=Tag;
    if(Break)Picked.Reset();
    Done(Break?TEXT("Group released."):TEXT("Group saved. Click any member to select it."));
}

bool FMillSession::Transform(FMillPlan& Out,FString Action,FIntPoint Delta,int32& Active,TSet<int32>& Result,FString& Why) const
{
    const bool Copy=Action==TEXT("Copy"),RotateSet=Action==TEXT("Rotate"),Reflect=Action==TEXT("Mirror");
    TSet<int32> Members=Picked;
    if(Selected)Members.Add(Selected);
    // Whole rooms carry their contents and shared openings. Keep a single player start.
    for(const auto& R:Plan.Items)if(R.IsRoom()&&Marked(R.Id))
        for(const auto& P:Plan.Items)
        {
            if(P.IsRoom()||P.Z!=R.Z||(Copy&&P.Kind==TEXT("Start")))continue;
            if(P.IsOpening())
            {
                bool Own=false;
                R.Walls([&](bool V,int Line,int Lo,int Hi,int)
                {
                    Own|=V?(!P.W&&P.X==Line&&P.Y>=Lo&&P.Bottom()<=Hi):
                        (!P.D&&P.Y==Line&&P.X>=Lo&&P.Right()<=Hi);
                });
                if(Own)Members.Add(P.Id);
            }
            else if(MillShape::Encloses(R,P))Members.Add(P.Id);
        }
    TSet<int32> Groups;
    for(const auto& I:Plan.Items)if(I.GroupId&&Members.Contains(I.Id))Groups.Add(I.GroupId);
    for(const auto& I:Plan.Items)if(Groups.Contains(I.GroupId)&&!Members.Contains(I.Id))
    {Why=TEXT("This group extends outside your selection. Ctrl + click it or ungroup first.");return false;}
    Out=Plan;
    if(Action==TEXT("Remove"))
    {
        Out.Items.RemoveAll([&](const auto& I){return Members.Contains(I.Id);});
        Active=0;return ValidChange(Out,Why);
    }
    int32 X=MAX_int32,Y=MAX_int32,X2=MIN_int32,Y2=MIN_int32;
    for(const auto& I:Plan.Items)if(Members.Contains(I.Id))
    {
        X=FMath::Min(X,I.X);Y=FMath::Min(Y,I.Y);
        X2=FMath::Max(X2,I.Right());Y2=FMath::Max(Y2,I.Bottom());
    }
    if(X==MAX_int32)return false;
    const int Tag=Out.NextId;
    for(auto I:Plan.Items)if(Members.Contains(I.Id))
    {
        if(Copy)
        {
            if(I.Kind==TEXT("Start"))continue;
            if(I.Id==Selected||Result.IsEmpty())Active=Out.NextId;
            I.Id=Out.NextId++;I.GroupId=Tag;I.X+=X2-X+Grid;
            Out.Items.Add(I);
        }
        else
        {
            if(Reflect)
            {
                I.X=X+X2-I.Right();
                if(I.Kind!=TEXT("DuctRun")&&I.Turn%2==0)I.Turn=(I.Turn+2)%4;
                for(auto& Q:I.Outline)Q.X=I.W-Q.X;
                Algo::Reverse(I.Outline);
            }
            else if(RotateSet)
            {
                const int Old=I.X;
                I.X=X+Y2-I.Bottom();I.Y=Y+Old-X;
                for(auto& Q:I.Outline)Q={I.D-Q.Y,Q.X};
                Swap(I.W,I.D);
                I.Turn=I.Kind==TEXT("DuctRun")?(I.Turn==2?2:1-I.Turn):(I.Turn+1)%4;
            }
            else {I.X+=Delta.X;I.Y+=Delta.Y;}
            *Out.Find(I.Id)=I;
        }
        if(Copy||Picked.Contains(I.Id))Result.Add(I.Id);
    }
    return ValidChange(Out,Why);
}
void FMillSession::Bulk(FString Action,FIntPoint Delta)
{
    if(!Current())return;
    FMillPlan Out;FString Why;int32 Id=Selected;TSet<int32> Next;
    if(!Transform(Out,Action,Delta,Id,Next,Why)){Say(Why);return;}
    Remember();Plan=MoveTemp(Out);Selected=Id;Picked=MoveTemp(Next);Tool=TEXT("Select");
    Done(Action+TEXT(" complete. Ctrl+Z to undo."));
}
FMillItem FMillSession::Dock(FMillItem Item) const
{
    if(!bDock||Multi()||Item.Polygon())return Item;
    const auto K=Item.Kind;
    const bool Room=Item.IsRoom(),Belt=K==TEXT("Belt"),Stairs=K==TEXT("Stair");
    if(!Room&&!Belt&&!Stairs&&K!=TEXT("Deck"))return Item;
    int32 Best=MAX_int32,DX=0,DY=0;
    for(const auto& T:Plan.Items)
    {
        if(Item.Id==T.Id||T.Polygon())continue;
        if(Room?(!T.IsRoom()||T.Z!=Item.Z):Belt?(T.Kind!=K||T.Z!=Item.Z):
            ((!T.IsRoom()&&T.Kind!=TEXT("Stair")&&T.Kind!=TEXT("Deck"))||
             (T.Z!=Item.Z&&!(T.Kind==TEXT("Stair")&&T.Top()==Item.Z)&&!(Stairs&&Item.Top()==T.Z))))continue;
        auto Try=[&](bool XAxis,int Gap,int Overlap,int Center,int Min,int Max)
        {
            if(FMath::Abs(Gap)>35||Overlap<=0)return;
            int Align=FMath::Abs(Center)<=35?Center:FMath::Abs(Min)<=25?Min:FMath::Abs(Max)<=25?Max:0;
            const int Weight=FMath::Abs(Gap)*10+FMath::Abs(Align);
            if(Weight>=Best)return;
            Best=Weight;DX=XAxis?Gap:Align;DY=XAxis?Align:Gap;
        };
        auto Axis=[&](bool XAxis)
        {
            if((Belt||Stairs)&&XAxis!=(Item.Turn%2==0))return;
            const int L=XAxis?Item.X:Item.Y,R=XAxis?Item.Right():Item.Bottom();
            const int A=XAxis?Item.Y:Item.X,B=XAxis?Item.Bottom():Item.Right();
            const int TL=XAxis?T.X:T.Y,TR=XAxis?T.Right():T.Bottom();
            const int TA=XAxis?T.Y:T.X,TB=XAxis?T.Bottom():T.Right();
            for(int Gap:{TL-R,TR-L})Try(XAxis,Gap,FMath::Min(TB,B)-FMath::Max(A,TA),(TA+TB-A-B)/2,TA-A,TB-B);
        };
        Axis(true);Axis(false);
    }
    Item.X+=DX;Item.Y+=DY;
    return Item;
}

bool FMillSession::InlineKey(const FKey& Key,bool Ctrl,bool Shift)
{
    if(Ctrl&&Key==EKeys::G){Group(Shift);return true;}
    if(Ctrl&&Key==EKeys::A)
    {
        ClearSelection();Selected=0;Tool=TEXT("Select");
        for(const auto& I:Plan.Items)if(I.Z==Z){Picked.Add(I.Id);Selected=I.Id;}
        TSet<int32> Groups;
        for(const auto& I:Plan.Items)if(I.Z==Z&&I.GroupId)Groups.Add(I.GroupId);
        for(const auto& I:Plan.Items)if(Groups.Contains(I.GroupId))Picked.Add(I.Id);
        Say(TEXT("Active floor selected, including linked group members."));return true;
    }
    if(Plotting()&&(Key==EKeys::BackSpace||(Ctrl&&Key==EKeys::Z)))
    {
        if(!Sketch.IsEmpty())Sketch.Pop();else RouteStart.Reset();
        Say(TEXT("Last point removed."));return true;
    }
    if(Tool==TEXT("Polygon")&&Key==EKeys::Enter){Point({},true);return true;}
    if(Key==EKeys::Enter&&Tool==TEXT("Route")){Use(TEXT("Select"));return true;}
    if(Current()&&!Ctrl&&(Key==EKeys::Up||Key==EKeys::Down||Key==EKeys::Left||Key==EKeys::Right))
    {
        const int D=Shift?10:Grid;
        const FIntPoint Step(Key==EKeys::Right?D:Key==EKeys::Left?-D:0,Key==EKeys::Down?D:Key==EKeys::Up?-D:0);
        if(Multi())Bulk(TEXT("Move"),Step);
        else {auto I=*Current();I.X+=Step.X;I.Y+=Step.Y;Commit(I);}
        return true;
    }
    return false;
}
FIntVector FMillSession::Node(FIntPoint P) const
{
    const FIntVector Raw(P.X,P.Y,Z+RouteLift);
    return bDock?MillDucts::Snap(Plan,Raw):Raw;
}
bool FMillSession::RoutePreview(FIntPoint P,TArray<FMillItem>& Items,FString& Reason) const
{
    return RouteStart&&MillDucts::Route(Plan,RouteStart.GetValue(),Node(P),Items,Reason);
}
void FMillSession::Point(FIntPoint P,bool Close)
{
    if(Tool==TEXT("Polygon"))
    {
        if(!Close&&(Sketch.Num()<3||P!=Sketch[0]))
        {
            if(Sketch.Num()>=128){Say(TEXT("Maximum 128 corners. Enter to close."));return;}
            if(Sketch.IsEmpty()||P!=Sketch.Last())Sketch.Add(P);
            Say(TEXT("Click the first corner or press Enter to close. Backspace removes the last point."));
            return;
        }
        FMillItem Room;Room.Z=Z;Room.H=Rise();Room.Name=TEXT("Custom room");
        FString Why;
        if(!MillShape::Set(Room,Sketch,Why)){Say(Why);return;}
        Commit(Room);return;
    }
    const auto Target=Node(P);
    if(!RouteStart){RouteStart=Target;Say(TEXT("Pick the other end. Change the active floor for a riser."));return;}
    TArray<FMillItem> Runs;FString Why;
    if(!RoutePreview(P,Runs,Why)){Say(Why);return;}
    auto Next=Plan;const int Tag=Next.NextId;
    for(auto& Run:Runs){Run.Id=Next.NextId++;Run.GroupId=Runs.Num()>1?Tag:0;Next.Items.Add(Run);}
    if(!ValidChange(Next,Why)){Say(Why);return;}
    Remember();Plan=MoveTemp(Next);RouteStart=Target;
    Done(TEXT("Route connected. Click to continue. Esc ends routing. Start on a run for a branch."));
}
void FMillSession::PolygonPreset(bool UShape)
{
    Sketch.Reset();
    const FIntPoint O=Plan.Items.IsEmpty()?FIntPoint(0,0):FIntPoint(Plan.Items[0].X,Plan.Items[0].Y);
    int Right=O.X;
    for(const auto& I:Plan.Items)if(I.IsRoom())Right=FMath::Max(Right,I.Right());
    const FIntPoint Base(Plan.Items.IsEmpty()?0:Right+Grid,O.Y);
    Sketch={{0,0},{1200,0},{1200,900}};
    if(UShape)Sketch.Append({{800,900},{800,400},{400,400},{400,900}});
    else Sketch.Append({{600,900},{600,400}});
    Sketch.Add({0,UShape?900:400});
    for(auto& Pt:Sketch)Pt+=Base;
    Tool=TEXT("Polygon");Point({},true);
}
void FMillSession::Study()
{
    if(!BeforeReset())return;
    Remember();ClearSelection();Plan=FMillPlan();Z=0;Tool=TEXT("Select");
    Document.Empty();
    auto Add=[&](const TCHAR* Kind,const TCHAR* Name,int X,int Y,int W,int D,int H,int Turn=0)
    {
        FMillItem I;I.Kind=Kind;I.Name=Name;I.Id=Plan.NextId++;I.X=X;I.Y=Y;I.W=W;I.D=D;I.H=H;I.Turn=Turn;
        Plan.Items.Add(I);
    };
    Add(TEXT("Room"),TEXT("Pump room"),0,0,400,800,400);
    Add(TEXT("Room"),TEXT("Press hall"),400,0,1200,800,400);
    Add(TEXT("Room"),TEXT("Control"),1600,0,400,800,400);
    for(int X:{400,1600})
    {
        Add(TEXT("Door"),TEXT("Direct route"),X,40,0,160,240);
        Add(TEXT("Door"),TEXT("Service route"),X,570,0,160,240);
    }
    Add(TEXT("Window"),TEXT("Control glass"),1600,280,0,160,225);
    Add(TEXT("Partition"),TEXT("Baffle A"),740,330,20,280,300);
    Add(TEXT("Partition"),TEXT("Baffle B"),1240,500,20,300,300);
    Add(TEXT("Press"),TEXT("Hydraulic press"),900,270,200,180,325);
    Add(TEXT("Console"),TEXT("Pump override"),1810,300,80,120,125,2);
    Add(TEXT("Start"),TEXT("Start"),160,80,80,80,190);
    Selected=2;Done(TEXT("Loop study   /   Walk the open lane, then return behind the press."));
}
