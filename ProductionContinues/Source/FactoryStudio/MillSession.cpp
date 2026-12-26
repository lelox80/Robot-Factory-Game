#include "MillSession.h"
#include "MillShape.h"
#include "MillDucts.h"
#include "MillCatalog.h"
#include "MillPresets.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace
{
bool XY(const FMillItem& A,const FMillItem& B)
{
    return A.X<B.Right() && B.X<A.Right() && A.Y<B.Bottom() && B.Y<A.Bottom();
}
bool Inside(const FMillItem& A,const FMillItem& B)
{
    return MillShape::Encloses(B,A);
}
bool Over(const FMillItem& A,const FMillItem& B)
{
    return A.BaseZ()<B.Top() && B.BaseZ()<A.Top();
}
int32 Side(const FMillItem& O,const FMillItem& R)
{
    if(!R.IsRoom() || O.Z<R.Z || O.Top()>R.Top()-20) return 0;
    if(R.Polygon())
    {
        int32 Match=0;
        R.Walls([&](bool V,int Line,int Lo,int Hi,int Sign)
        {
            if(V?(!O.W&&O.X==Line&&O.Y>=Lo+20&&O.Bottom()<=Hi-20):
                 (!O.D&&O.Y==Line&&O.X>=Lo+20&&O.Right()<=Hi-20))Match=Sign>0?1:2;
        });
        return Match;
    }
    if(O.W==0 && O.Y>=R.Y+20 && O.Bottom()<=R.Bottom()-20)
        return O.X==R.X ? 1 : O.X==R.Right() ? 2 : 0;
    if(O.D==0 && O.X>=R.X+20 && O.Right()<=R.Right()-20)
        return O.Y==R.Y ? 1 : O.Y==R.Bottom() ? 2 : 0;
    return 0;
}
int32 Links(const FMillPlan& P,const FMillItem& O)
{
    int32 Flags=0;
    for(const auto& R:P.Items) Flags|=Side(O,R);
    return Flags;
}
// Work with a projected contact rectangle for both sides of the wall.
// Ladders occupy wall space. A duct needs the far side clear as well.
bool TouchesWall(const FMillItem& Face,const FMillItem& R)
{
    if(!R.IsRoom()||!Over(Face,R))return false;
    if(R.Polygon())
    {
        bool Found=false;
        R.Walls([&](bool V,int Line,int Lo,int Hi,int)
        {
            Found|=V?(!Face.W&&Line==Face.X&&Lo<Face.Bottom()&&Hi>Face.Y):
                (!Face.D&&Line==Face.Y&&Lo<Face.Right()&&Hi>Face.X);
        });
        return Found;
    }
    return !Face.W ? (Face.X==R.X||Face.X==R.Right())&&Face.Y<R.Bottom()&&Face.Bottom()>R.Y :
                     (Face.Y==R.Y||Face.Y==R.Bottom())&&Face.X<R.Right()&&Face.Right()>R.X;
}
bool Crowded(const FMillItem& A,const FMillItem& B)
{
    if(!Over(A,B))return false;
    return (!A.W&&!B.W&&A.X==B.X&&A.Y<B.Bottom()+20&&A.Bottom()+20>B.Y)||
           (!A.D&&!B.D&&A.Y==B.Y&&A.X<B.Right()+20&&A.Right()+20>B.X);
}
bool Validate(const FMillPlan& P,const FMillItem& I,FString& Reason)
{
    auto Bad=[&](const TCHAR* Why){Reason=Why;return false;};
    if(I.X< -500000||I.X>500000||I.Y< -500000||I.Y>500000||I.Z< -100000||I.Z>100000||
       I.W<0||I.D<0||I.W>50000||I.D>50000||I.H<5||I.H>50000||I.Name.Len()>80||I.Turn<0||I.Turn>3)
        return Bad(TEXT("Outside building limits. Check dimensions."));
    if(I.GroupId<0||(!I.Outline.IsEmpty()&&!MillShape::Valid(I)))return Bad(TEXT("Invalid outline. Keep edges apart."));
    if(I.Kind==TEXT("DuctRun"))
    {
        if(I.bMounted||!P.Floors.Contains(I.Z)||I.Lift<0||I.Lift>50000||I.Turn>2||
           (I.Turn!=0&&I.W!=150)||(I.Turn!=1&&I.D!=150)||(I.Turn!=2&&I.H!=150)||
           FMath::Min3(I.W,I.D,I.H)<150)return Bad(TEXT("Redraw this duct with the route tool."));
        return true;
    }
    if(I.Kind!=TEXT("Room")&&!I.IsOpening()&&I.Kind!=TEXT("Stair")&&I.Kind!=TEXT("Start")&&
       I.Kind!=TEXT("Partition")&&I.Kind!=TEXT("Shaft")&&I.Kind!=TEXT("Deck")&&
       !MillCatalog().ContainsByPredicate([&](const auto& K){return K.Kind==I.Kind;}))
        return Bad(TEXT("Unsupported object type."));
    if(!P.Floors.Contains(I.Z)) return Bad(TEXT("Choose a defined level."));
    if((I.bMounted&&!I.CanMount())||I.Lift<0||I.Lift>50000||
       (I.Lift&&(!I.bMounted||I.Kind!=TEXT("Vent"))))
        return Bad(TEXT("Invalid wall attachment or sill height."));
    if(I.bMounted && (I.W<10||I.D<10))return Bad(TEXT("Increase width and depth."));
    if(I.bMounted)
    {
        const auto Face=I.WallFace();
        if(I.Kind==TEXT("Ladder")&&(I.Turn%2?I.D:I.W)<25)
            return Bad(TEXT("A wall ladder needs at least 25 cm depth."));
        bool Host=false;
        for(const auto& R:P.Items)
        {
            if(R.Id==I.Id)continue;
            if(R.IsRoom())
            {
                if(Inside(I,R)&&Side(Face,R)&&I.Z>=R.Z)Host=true;
                if(I.Kind==TEXT("Vent")&&TouchesWall(Face,R)&&!Side(Face,R))
                    return Bad(TEXT("Keep the vent clear of corners and floor slabs on both sides."));
            }
            else if(R.Kind==TEXT("Partition")&&R.Z<=I.Z&&R.Top()>=I.Top())
            {
                const bool AlongY=R.D>R.W;
                const bool Match=AlongY?!Face.W&&Face.X==R.X+R.W/2&&Face.Y>=R.Y+20&&Face.Bottom()<=R.Bottom()-20:
                    !Face.D&&Face.Y==R.Y+R.D/2&&Face.X>=R.X+20&&Face.Right()<=R.Right()-20;
                if(Match&&FMath::Min(R.W,R.D)<(AlongY?I.W:I.D))Host=true;
            }
            else if((R.IsOpening()&&Crowded(Face,R))||(R.bMounted&&Crowded(Face,R.WallFace())))
                return Bad(TEXT("Keep 20 cm clear of other openings and wall fittings."));
        }
        if(!Host)return Bad(TEXT("Mount inside a room, clear of corners and ceiling. Shift-drag to detach."));
        return true;
    }
    if(I.IsOpening())
    {
        if((I.W==0)==(I.D==0)||I.W+I.D<80||I.H<(I.Kind==TEXT("Window")?130:200))
            return Bad(TEXT("Opening must be on one axis with enough clearance."));
        if(!Links(P,I))return Bad(TEXT("Place the opening on a wall, clear of the corners."));
    }
    else if(I.W<10||I.D<10) return Bad(TEXT("Increase width and depth."));
    if(I.IsRoom() && (I.W<150 || I.D<150 || I.H<240)) return Bad(TEXT("Minimum room is 1.5 x 1.5 m, 2.4 m high."));
    if(I.IsRoom() && I.Top()>100000)return Bad(TEXT("Roof above maximum elevation."));
    if(I.Kind==TEXT("Stair"))
    {
        if((I.Turn%2?I.D:I.W)<I.H*1.4+150 || (I.Turn%2?I.W:I.D)<120 || I.H<50 || I.H>3000)
            return Bad(TEXT("Stair needs 1.4 x rise + 1.5 m landing and 1.2 m width."));
    }
    for(const auto& R:P.Items)
    {
        if(R.Id==I.Id || !Over(I,R)) continue;
        if(I.IsRoom() && R.IsRoom() && MillShape::Intersects(I,R)) return Bad(TEXT("Room overlaps another volume, including open space above a hall."));
        if(I.IsOpening()&&R.bMounted&&Crowded(I,R.WallFace()))
            return Bad(TEXT("Keep 20 cm clear of wall fittings."));
        if(I.IsOpening() && R.IsOpening() && I.W==0 && R.W==0 && I.X==R.X && I.Y<R.Bottom()+20 && I.Bottom()+20>R.Y)
            return Bad(TEXT("Keep openings at least 20 cm apart."));
        if(I.IsOpening() && R.IsOpening() && I.D==0 && R.D==0 && I.Y==R.Y && I.X<R.Right()+20 && I.Right()+20>R.X)
            return Bad(TEXT("Keep openings at least 20 cm apart."));
        if(I.IsOpening()&&TouchesWall(I,R)&&!Side(I,R))
            return Bad(TEXT("Opening must fit both rooms. Stay clear of edges and slabs."));
    }
    return true;
}
bool Preserve(const FMillPlan& Before,const FMillPlan& After,FString& Why)
{
    for(const auto& O:After.Items)
    {
        if(!O.IsOpening()) continue;
        if(!Validate(After,O,Why)) return false;
        const auto* Old=Before.Find(O.Id);
        if(Old && Links(Before,*Old)==3 && Links(After,O)!=3)
        {
            Why=TEXT("This would disconnect a shared opening. Move or remove the opening first.");
            return false;
        }
    }
    return true;
}
void Level(FMillPlan& P,int32 Z)
{
    P.Floors.AddUnique(Z);
    P.Floors.Sort();
}
}

int32 FMillSession::Rise() const
{
    for(int32 Next:Plan.Floors) if(Next>=Z+240) return Next-Z;
    return 400;
}

FMillItem FMillSession::NewItem(FIntPoint A,FIntPoint B) const
{
    FMillItem I;
    I.X=A.X;I.Y=A.Y;I.Z=Z;I.Kind=Tool;I.Turn=Turn;
    I.Name=Tool;
    I.W=800;I.D=600;I.H=Rise();
    if(const auto* Preset=MillPresets().FindByPredicate([&](const auto& K){return K.Label==Tool;}))
    {
        I.Kind=TEXT("Room");I.W=Preset->W;I.D=Preset->D;I.H=Preset->H;
        if(Turn%2)Swap(I.W,I.D);
        return I;
    }
    const auto* Prop=MillCatalog().FindByPredicate([&](const auto& T){return T.Kind==Tool;});
    if(Prop){I.W=Prop->W;I.D=Prop->D;I.H=Prop->H;I.Name=Prop->Label;}
    if(Tool==TEXT("Stair")){I.W=I.H*3/2+150;I.D=200;}
    if(Tool==TEXT("Deck")){I.W=600;I.D=200;I.H=20;}
    if(Tool==TEXT("Shaft")){I.W=250;I.D=250;}
    if(Tool==TEXT("Partition")){I.W=400;I.D=20;I.H-=20;}
    if(Tool==TEXT("Start")){I.W=80;I.D=80;I.H=190;}
    if(Turn%2) Swap(I.W,I.D);
    if(I.IsOpening())
    {
        const int32 Width=Tool==TEXT("Gate")?320:160;
        I.H=Tool==TEXT("Window")?220:Tool==TEXT("Gate")?350:240;
        I.W=Width;I.D=0;
        int32 Best=FMath::Max(Grid,60)+1;
        for(const auto& R:Plan.Items) if(R.IsRoom()&&R.Z<=Z&&R.Top()>Z)
        {
            auto Try=[&](bool V,int32 Wall,int32 Lo,int32 Hi)
            {
                const int32 Dist=FMath::Abs((V?A.X:A.Y)-Wall);
                const int32 Along=V?A.Y:A.X;
                if(Dist>=Best||Along<Lo||Along>Hi||Hi-Lo<Width+40) return;
                Best=Dist;
                const int32 S=FMath::Clamp(Along-Width/2,Lo+20,Hi-Width-20);
                I.X=V?Wall:S;I.Y=V?S:Wall;
                I.W=V?0:Width;I.D=V?Width:0;
            };
            R.Walls([&](bool V,int Line,int Lo,int Hi,int){Try(V,Line,Lo,Hi);});
        }
        return I;
    }
    if(A!=B && Tool!=TEXT("Start"))
    {
        I.X=FMath::Min(A.X,B.X);I.Y=FMath::Min(A.Y,B.Y);
        const int32 DX=FMath::Abs(A.X-B.X),DY=FMath::Abs(A.Y-B.Y);
        if(Tool==TEXT("Partition")||Tool==TEXT("Belt")||Tool==TEXT("Vent")||Tool==TEXT("Stair"))
        {
            const int32 Width=Turn%2?I.W:I.D;
            I.Turn=DX>=DY ? (B.X>A.X?0:2) : (B.Y>A.Y?1:3);
            I.W=DX>=DY?DX:Width;I.D=DX>=DY?Width:DY;
            if(DX>=DY) I.Y=A.Y;else I.X=A.X;
        }
        else {I.W=DX;I.D=DY;}
    }
    else if(Tool==TEXT("Start") || Prop){I.X-=I.W/2;I.Y-=I.D/2;}
    return I;
}

bool FMillSession::Check(const FMillItem& I,FString& Reason) const
{
    if(Multi()&&I.Id==Selected&&Current()&&(I.X!=Current()->X||I.Y!=Current()->Y))
    {
        FMillPlan Next;
        int32 Id=Selected;TSet<int32> Result;
        return Transform(Next,TEXT("Move"),{I.X-Current()->X,I.Y-Current()->Y},Id,Result,Reason);
    }
    if(!I.Id && Plan.Items.Num()>=10000){Reason=TEXT("This plan has reached 10,000 objects.");return false;}
    if(!Validate(Plan,I,Reason))return false;
    if(I.Kind==TEXT("DuctRun")&&!MillDucts::ClearSpan(Plan,I))
    {Reason=TEXT("Duct blocked. Move the obstacle or redraw this run.");return false;}
    if(I.IsOpening())
    {
        const auto* Old=Plan.Find(I.Id);
        if(Old&&Links(Plan,*Old)==3&&Links(Plan,I)!=3)
        {Reason=TEXT("Keep this door on both adjoining rooms.");return false;}
    }
    if(I.IsRoom())
    {
        // For a changed room test affected contacts, including the translated fittings.
        const auto* Previous=Plan.Find(I.Id);
        const bool Moving=Previous&&Previous->W==I.W&&Previous->D==I.D&&
                          (I.X!=Previous->X||I.Y!=Previous->Y);
        if(Moving&&!CarriesGroup(*Previous)){Reason=TEXT("Select the linked group too, or ungroup before moving.");return false;}
        for(const auto& M:Plan.Items)if(M.bMounted)
        {
            const auto Face=M.WallFace();
            const bool Host=Previous&&Inside(M,*Previous)&&Side(Face,*Previous);
            if(Host&&Moving&&M.Z==I.Z)
            {
                if(M.Kind==TEXT("Vent")&&Links(Plan,Face)==3)
                {Reason=TEXT("Detach the shared vent before moving this room.");return false;}
                continue;
            }
            if((Host&&(!Inside(M,I)||!Side(Face,I)))||
                (M.Kind==TEXT("Vent")&&TouchesWall(Face,I)&&!Side(Face,I)))
            {Reason=TEXT("Move or detach the wall fitting before changing this room.");return false;}
        }
        // The live drag path must stay linear even with several hundred rooms.
        // Only a wall of the changed room can invalidate an existing connection.
        const auto* Old=Plan.Find(I.Id);
        for(const auto& O:Plan.Items)if(O.IsOpening())
        {
            if(Old&&Side(O,*Old)&&Side(O,*Old)!=Side(O,I))
            {
                Reason=TEXT("This would disconnect a wall opening. Move or remove the opening first.");
                return false;
            }
            if(!Over(O,I)||Side(O,I))continue;
            if(TouchesWall(O,I))
            {Reason=TEXT("Move the room clear of the existing opening.");return false;}
        }
    }
    return true;
}
bool FMillSession::ValidChange(const FMillPlan& Candidate,FString& Reason) const
{
    if(Candidate.Items.Num()>10000){Reason=TEXT("This plan would exceed 10,000 objects.");return false;}
    for(const auto& I:Candidate.Items)
    {
        if(!Validate(Candidate,I,Reason))return false;
        if(I.Kind==TEXT("DuctRun")&&!MillDucts::ClearSpan(Candidate,I))
        {Reason=TEXT("Duct blocked. Move the obstacle or redraw this run.");return false;}
    }
    return Preserve(Plan,Candidate,Reason);
}
void FMillSession::Remember()
{
    if(Past.Num()>=75)Past.RemoveAt(0);
    Past.Add({Plan,Z,Selected,Picked}); Future.Reset();
}
void FMillSession::Done(FString Text)
{
    if(!bTesting && !Save(TEXT("_Recovery"),false))Text=TEXT("Recovery save failed. Check free disk space.");
    Say(MoveTemp(Text));
}
void FMillSession::Restore(TArray<FState>& From,TArray<FState>& To)
{
    if(From.IsEmpty())return;
    To.Add({Plan,Z,Selected,Picked});
    auto Prev=From.Pop();Plan=MoveTemp(Prev.Data);Selected=Prev.Selection;Z=Prev.Level;ClearSelection();Picked=MoveTemp(Prev.Picked);Tool=TEXT("Select");
    Done(TEXT("Restored previous layout."));
}
void FMillSession::Undo(){Restore(Past,Future);}
void FMillSession::Redo(){Restore(Future,Past);}
void FMillSession::Use(FString Kind)
{
    ClearSelection();Tool=MoveTemp(Kind); Selected=0;Turn=0;
    if(Tool==TEXT("Polygon")){Say(TEXT("Click each corner. Click the first point or press Enter to finish. Backspace removes a point."));return;}
    if(Tool==TEXT("Route")){Say(TEXT("Click a start, then an end. Change floor between clicks for a riser. Esc ends routing."));return;}
    Say(Tool==TEXT("Select")?TEXT("Select a shape. Drag its edges or pull the height grip."):
        (Tool==TEXT("Door")||Tool==TEXT("Window")||Tool==TEXT("Gate"))?TEXT("Click a wall. Shared openings cut both rooms."):
        Tool==TEXT("Vent")?TEXT("3D: click a wall to cut a linked vent. Shift for free placement. Plan: draw a free duct."):
        Tool==TEXT("Ladder")?TEXT("3D: click a wall to mount. Shift for free placement."):
        Tool==TEXT("Stair")?TEXT("Drag from foot to landing or click for automatic length. R turns."):
        Tool==TEXT("Start")?TEXT("Click a clear spot on the floor to set the player start."):
        TEXT("Drag a footprint, or click for the default size. R turns. Esc selects."));
}
void FMillSession::Select(int32 Id)
{
    ClearSelection();Selected=Id;Tool=TEXT("Select");
    if(Current()&&Current()->GroupId)
    {
        for(const auto& P:Plan.Items)if(P.GroupId==Current()->GroupId)Picked.Add(P.Id);
        if(Multi()){Say(TEXT("Group selected. Drag to move. Ctrl+G groups, Ctrl+Shift+G separates."));return;}
    }
    if(Current()&&Current()->bMounted)
    {
        Say(Current()->Kind==TEXT("Vent")?TEXT("Linked cut. Pull Sill to change height. R flips sides. Shift-drag to detach."):
            TEXT("Ladder mounted. Drag along the wall or Shift-drag to detach."));return;
    }
    Say(Current()?TEXT("Drag to move. Edit dimensions in metres. Delete removes."):TEXT("Select a shape or choose a build tool."));
}
void FMillSession::Commit(FMillItem I)
{
    if(Multi()&&Current()&&I.Id==Selected)
    {
        Bulk(TEXT("Move"),{I.X-Current()->X,I.Y-Current()->Y});return;
    }
    if(I.Kind==TEXT("Start"))for(const auto& R:Plan.Items)if(R.Kind==I.Kind)I.Id=R.Id;
    FString Why;
    if(!Check(I,Why)){Say(Why);return;}
    if(const auto* Preset=MillPresets().FindByPredicate([&](const auto& K){return K.Label==Tool;}))
        if(Plan.Items.Num()+1+Preset->Props.Num()>10000){Say(TEXT("Not enough space for this preset."));return;}
    // Check the final positions of any translated attachments against neighbours.
    if((I.IsRoom()||I.Kind==TEXT("Partition"))&&Plan.Items.ContainsByPredicate([](const auto& O){return O.bMounted;}))
    {
        auto Candidate=Plan;
        if(auto* Old=Candidate.Find(I.Id))
        {
            if(I.IsRoom()&&Old->W==I.W&&Old->D==I.D)
                for(auto& P:Candidate.Items)if(P.bMounted&&P.Z==I.Z&&Inside(P,*Old))
                {P.X+=I.X-Old->X;P.Y+=I.Y-Old->Y;}
            *Old=I;
        }
        else {auto Added=I;Added.Id=Candidate.NextId;Candidate.Items.Add(Added);}
        for(const auto& M:Candidate.Items)if(M.bMounted&&!Validate(Candidate,M,Why)){Say(Why);return;}
    }
    Remember();
    if(auto* Existing=Plan.Find(I.Id))
    {
        // A translation carries the furniture. Stretching a wall leaves fixtures in place.
        if(I.IsRoom()&&I.W==Existing->W&&I.D==Existing->D&&(I.X!=Existing->X||I.Y!=Existing->Y))
        {
            for(auto& P:Plan.Items)if(!P.IsRoom()&&!P.IsOpening()&&P.Z==I.Z&&Inside(P,*Existing))
            {P.X+=I.X-Existing->X;P.Y+=I.Y-Existing->Y;}
        }
        *Existing=I;
    }
    else
    {
        I.Id=Plan.NextId++;Plan.Items.Add(I);
        if(const auto* Preset=MillPresets().FindByPredicate([&](const auto& K){return K.Label==Tool;}))
        {
            for(auto P:Preset->Props)
            {
                for(int32 N=0;N<I.Turn;N++)
                {
                    const int32 OldX=P.X;
                    P.X=(N%2?Preset->W:Preset->D)-P.Bottom();P.Y=OldX;
                    Swap(P.W,P.D);P.Turn=(P.Turn+1)%4;
                }
                P.X+=I.X;P.Y+=I.Y;P.Z=I.Z;P.Id=Plan.NextId++;
                Plan.Items.Add(P);
            }
        }
    }
    ClearSelection();Selected=I.Id;Tool=TEXT("Select");
    if(I.bMounted)
    {
        Done(I.Kind==TEXT("Vent")?TEXT("Wall opening linked. Drag to slide, pull the sill up or down. Shift-drag to detach."):
            TEXT("Ladder mounted. Drag along the wall or Shift-drag to detach."));return;
    }
    Done(I.IsOpening() && Links(Plan,I)==3?TEXT("Shared opening linked across both rooms."):I.Name+TEXT(" updated."));
}
bool FMillSession::Change(FMillPlan Candidate,int32 Id,FString Text)
{
    FString Why;
    if(!ValidChange(Candidate,Why)){Say(Why);return false;}
    Remember();ClearSelection();Plan=MoveTemp(Candidate);Selected=Id;Tool=TEXT("Select");
    if(Current()) Z=Current()->Z;
    Done(MoveTemp(Text));return true;
}
void FMillSession::Remove()
{
    if(Multi()){Bulk(TEXT("Remove"));return;}
    if(!Current())return;
    FMillPlan Next=Plan;
    Next.Items.RemoveAll([&](const FMillItem& I){return I.Id==Selected;});
    Change(MoveTemp(Next),0,TEXT("Removed. Ctrl+Z to undo."));
}
void FMillSession::Rotate()
{
    if(Multi()){Bulk(TEXT("Rotate"));return;}
    if(Current()&&Current()->Kind==TEXT("DuctRun")){Say(TEXT("Rotate a complete route or redraw this run."));return;}
    if(!Current()){Turn=(Turn+1)%4;Say(FString::Printf(TEXT("Placement rotation: %d degrees"),Turn*90));return;}
    auto I=*Current();
    if(I.IsRoom())
    {
        if(!CarriesGroup(I)){Say(TEXT("Ungroup linked items before rotating this room."));return;}
        FMillPlan Next=Plan;
        for(auto& P:Next.Items)if(!P.IsRoom()&&!P.IsOpening()&&P.Z==I.Z&&Inside(P,I))
        {
            const int32 LocalX=P.X-I.X;
            P.X=I.X+I.Bottom()-P.Bottom();P.Y=I.Y+LocalX;
            P.Turn=P.Kind==TEXT("DuctRun")?(P.Turn==2?2:1-P.Turn):(P.Turn+1)%4;Swap(P.W,P.D);
        }
        auto* R=Next.Find(I.Id);
        for(auto& Pt:R->Outline)Pt={R->D-Pt.Y,Pt.X};
        Swap(R->W,R->D);
        Change(MoveTemp(Next),I.Id,TEXT("Room rotated about its plan origin. Check connections."));return;
    }
    if(I.bMounted)
    {
        // Flip around the fixed opening when both sides have a room.
        if(I.Turn%2)I.Y+=I.Turn==1?-I.D:I.D;else I.X+=I.Turn==0?-I.W:I.W;
        I.Turn=(I.Turn+2)%4; Commit(I);return;
    }
    if(I.IsOpening()){Say(TEXT("Openings follow their wall."));return;}
    I.Turn=(I.Turn+1)%4;Swap(I.W,I.D);Commit(I);
}
void FMillSession::Duplicate()
{
    if(Multi()){Bulk(TEXT("Copy"));return;}
    if(!Current()||Current()->Kind==TEXT("Start")) return;
    if(Current()->IsRoom())
    {
        auto Room=*Current();
        FMillPlan Next=Plan;
        if(!CarriesGroup(Room)){Say(TEXT("Select the linked group too, or ungroup before copying."));return;}
        TMap<int32,int32> Groups;
        auto Copy=Room; Copy.Id=Next.NextId++;Copy.GroupId=0;Copy.X+=Room.W;
        Next.Items.Add(Copy);
        for(auto Prop:Plan.Items)
        {
            if(Prop.IsRoom()||Prop.IsOpening()||Prop.Kind==TEXT("Start")||Prop.Z!=Room.Z||!Inside(Prop,Room))continue;
            Prop.Id=Next.NextId++;Prop.X+=Room.W;
            if(Prop.GroupId)Prop.GroupId=Groups.FindOrAdd(Prop.GroupId,Prop.Id);
            Next.Items.Add(Prop);
        }
        Change(MoveTemp(Next),Copy.Id,TEXT("Room and its contents copied to the right. Add connections."));
        return;
    }
    auto I=*Current();I.Id=0;I.GroupId=0;
    const int32 Delta=I.IsOpening()?50:0;
    if(I.bMounted){if(I.Turn%2)I.X+=I.W+20;else I.Y+=I.D+20;}
    else if(I.W)I.X+=I.W+Delta;else I.Y+=I.D+Delta;
    Commit(I);
}
void FMillSession::Storey(int32 At)
{
    if(At< -100000||At>100000){Say(TEXT("Outside level limits."));return;}
    if(!Plan.Floors.Contains(At)){Remember();Level(Plan,At);}
    if(Tool==TEXT("Route")){Z=At;Say(TEXT("Routing on this floor. Click to connect. Esc ends routing."));return;}
    ClearSelection();Z=At;Selected=0;Tool=TEXT("Select");Done(TEXT("Active floor changed. Hatched rooms continue from below."));
}
void FMillSession::Stack()
{
    if(!Current()||!Current()->IsRoom())return;
    auto I=*Current();I.Id=Plan.NextId;I.GroupId=0;I.Z=I.Top();I.H=400;
    FMillPlan Next=Plan; Level(Next,I.Z);
    for(int32 F:Next.Floors)if(F>=I.Z+240){I.H=F-I.Z;break;}
    Next.NextId++; Next.Items.Add(I);
    Change(MoveTemp(Next),I.Id,TEXT("Room added above the roof. Add stairs to connect it."));
}
void FMillSession::Split(bool Horizontal)
{
    if(!Current()||!Current()->IsRoom())return;
    FMillPlan Next=Plan;auto& A=*Next.Find(Selected);auto B=A;
    if(Horizontal){A.D=(A.D/2/Grid)*Grid;B.Y+=A.D;B.D-=A.D;}
    else {A.W=(A.W/2/Grid)*Grid;B.X+=A.W;B.W-=A.W;}
    B.Id=Next.NextId++;Next.Items.Add(B);
    Change(MoveTemp(Next),B.Id,TEXT("Room divided. Add a door to join the two spaces."));
}
void FMillSession::Join()
{
    if(!Current()||!Current()->IsRoom()||Current()->Polygon())return;
    auto A=*Current();
    for(const auto& B:Plan.Items)
    {
        if(!B.IsRoom()||B.Polygon()||B.Z!=A.Z||B.H!=A.H) continue;
        bool X=A.Y==B.Y&&A.D==B.D&&(A.Right()==B.X||B.Right()==A.X);
        bool Y=A.X==B.X&&A.W==B.W&&(A.Bottom()==B.Y||B.Bottom()==A.Y);
        if(!X&&!Y)continue;
        FMillPlan Next=Plan;
        Next.Items.RemoveAll([&](const FMillItem& I){return I.Id==B.Id||(I.IsOpening()&&Side(I,A)&&Side(I,B));});
        if(X){A.X=FMath::Min(A.X,B.X);A.W+=B.W;}else{A.Y=FMath::Min(A.Y,B.Y);A.D+=B.D;}
        *Next.Find(A.Id)=A;
        Change(MoveTemp(Next),A.Id,TEXT("Joined the first full-edge neighbour. Internal openings removed."));return;
    }
    Say(TEXT("Needs an equal-height room along one full edge."));
}
void FMillSession::ToggleRoofs(){Remember();Plan.bRoofs=!Plan.bRoofs;Done(Plan.bRoofs?TEXT("Roofs on."):TEXT("Cutaway enabled. Upper floors stay solid."));}
bool FMillSession::BeforeReset()
{
    if(bTesting||Plan.Items.IsEmpty()||Save(TEXT("_BeforeReset"),false))return true;
    Say(TEXT("Could not save your previous layout. Reset cancelled."));return false;
}
bool FMillSession::CarriesGroup(const FMillItem& Room) const
{
    TSet<int32> Groups;
    auto Carried=[&](const FMillItem& P){return !P.IsRoom()&&!P.IsOpening()&&P.Z==Room.Z&&Inside(P,Room);};
    for(const auto& P:Plan.Items)if(P.GroupId&&Carried(P))Groups.Add(P.GroupId);
    for(const auto& P:Plan.Items)if(Groups.Contains(P.GroupId)&&!Carried(P))return false;
    return true;
}
void FMillSession::Blank()
{
    if(!BeforeReset())return;
    Remember();ClearSelection();Plan=FMillPlan();Z=0;Selected=0;Tool=TEXT("Room");Done(TEXT("Drag to draw the first room. Ctrl+Z restores the last plan."));
}
void FMillSession::Example()
{
    if(!BeforeReset())return;
    Remember();ClearSelection();Plan=FMillPlan();Plan.Floors={-400,0,400,800};
    auto Add=[&](const TCHAR* K,const TCHAR* N,int32 X,int32 Y,int32 Z0,int32 W,int32 D,int32 H,int32 R=0)
    {
        FMillItem I;I.Kind=K;I.Name=N;I.Id=Plan.NextId++;I.X=X;I.Y=Y;I.Z=Z0;I.W=W;I.D=D;I.H=H;I.Turn=R;Plan.Items.Add(I);
    };
    Add(TEXT("Room"),TEXT("Press hall"),0,0,0,2400,1600,1200);
    Add(TEXT("Room"),TEXT("Workshop"),2400,400,0,1200,1000,400);
    Add(TEXT("Room"),TEXT("Control"),2400,400,400,1200,1000,400);
    Add(TEXT("Room"),TEXT("Crane service"),2400,400,800,1200,1000,400);
    Add(TEXT("Room"),TEXT("Pumps"),2400,400,-400,1200,1000,400);
    Add(TEXT("Room"),TEXT("Maintenance"),0,900,-400,2400,500,400);
    Add(TEXT("Gate"),TEXT("Workshop gate"),2400,640,0,0,320,350);
    Add(TEXT("Door"),TEXT("Service door"),2400,1080,-400,0,160,240);
    Add(TEXT("Door"),TEXT("Gallery access"),2400,720,400,0,160,240);
    Add(TEXT("Door"),TEXT("Crane access"),2400,720,800,0,160,240);
    Add(TEXT("Deck"),TEXT("Gallery"),2000,400,400,400,1000,20);
    Add(TEXT("Deck"),TEXT("Crane bridge"),0,650,800,2400,300,20);
    Add(TEXT("Stair"),TEXT("Pump stairs"),2600,1100,-400,750,200,400);
    Add(TEXT("Stair"),TEXT("Office stairs"),2600,500,0,750,200,400,2);
    Add(TEXT("Stair"),TEXT("Bridge stairs"),2600,1100,400,750,200,400);
    Add(TEXT("Press"),TEXT("Hydraulic press"),250,200,0,450,350,580);
    Add(TEXT("Press"),TEXT("Hydraulic press"),1050,200,0,450,350,580);
    Add(TEXT("Belt"),TEXT("Line 03"),200,1100,0,1500,150,100);
    Add(TEXT("Console"),TEXT("Console"),3100,790,400,300,100,130);
    Add(TEXT("Pump"),TEXT("Pump"),2900,530,-400,300,200,180);
    Add(TEXT("Vent"),TEXT("Air duct"),200,950,-400,1050,150,150);
    Add(TEXT("Start"),TEXT("Start"),1950,760,0,80,80,190);
    Z=0;Selected=1;Tool=TEXT("Select");Done(TEXT("Foundry sample   /   Drag a room edge or pull its height grip."));
}

TArray<FMillIssue> FMillSession::Issues() const
{
    TArray<FMillIssue> Out;
    auto Flag=[&](const FMillItem& I,const TCHAR* Why){Out.Add({I.Id,I.Name+TEXT("  /  ")+Why});};
    bool Start=false;
    for(const auto& I:Plan.Items)
    {
        FString Why;
        if(!Validate(Plan,I,Why)){Flag(I,*Why);continue;}
        if(I.Kind==TEXT("DuctRun")&&!MillDucts::ClearSpan(Plan,I))Flag(I,TEXT("Duct blocked. Move the obstacle or redraw."));
        if(I.IsRoom())
        {
            bool Connected=false;
            for(const auto& O:Plan.Items)
            {
                if(O.IsOpening()&&O.Kind!=TEXT("Window")&&Side(O,I)&&Links(Plan,O)==3) Connected=true;
                if(O.Kind==TEXT("Stair") && Inside(O,I) && (O.Z==I.Z||O.Top()==I.Z)) Connected=true;
            }
            if(!Connected && Plan.Items.Num()>1) Flag(I,TEXT("No linked entrance"));
            continue;
        }
        if(I.Kind==TEXT("DuctRun"))continue;
        if(I.Kind==TEXT("Start"))Start=true;
        if(I.IsOpening()&&I.Kind==TEXT("Window"))continue;
        bool Supported=false,Landing=false;
        for(const auto& R:Plan.Items)
        {
            if(R.Id==I.Id)continue;
            if(R.IsRoom()||R.Kind==TEXT("Deck"))
            {
                if(R.Z==I.Z&&(I.IsOpening()?Side(I,R)!=0||Inside(I,R):Inside(I,R)))Supported=true;
                if(R.Z==I.Top()&&XY(I,R))Landing=true;
                if(R.IsRoom() && R.Z==I.Z && Inside(I,R) && I.Top()>R.Top()-20 && I.Kind!=TEXT("Stair")&&I.Kind!=TEXT("Shaft"))
                    Flag(I,TEXT("Intersects ceiling"));
            }
            if((I.IsOpening()||I.Kind==TEXT("Start")) && !R.IsRoom()&&!R.IsOpening()&&R.Kind!=TEXT("Deck")&&R.Kind!=TEXT("Start")&&Over(I,R))
            {
                auto Buffer=I;Buffer.X-=45;Buffer.Y-=45;Buffer.W+=90;Buffer.D+=90;
                if(XY(Buffer,R))Flag(I,TEXT("Check clearance"));
            }
        }
        if(!Supported && I.Kind!=TEXT("Deck")&&I.Kind!=TEXT("Shaft"))Flag(I,TEXT("Check floor support"));
        if(I.Kind==TEXT("Stair")&&!Landing)Flag(I,TEXT("No upper room or deck"));
        if(I.Kind==TEXT("Shaft"))Flag(I,TEXT("Open shaft: check guard rails"));
    }
    if(!Start)Out.Add({0,TEXT("Set a player start before walking")});
    else
    {
        // Structural reachability only. Walking speed, obstacles and jump routes require PIE.
        TMap<int32,TArray<int32>> Adjacent;
        TSet<int32> Seen;
        TArray<int32> Pending;
        for(const auto& Via:Plan.Items)
        {
            const bool Spawn=Via.Kind==TEXT("Start");
            const bool Step=Via.Kind==TEXT("Stair");
            if(!Spawn && !Step && (!Via.IsOpening()||Via.Kind==TEXT("Window")))continue;
            TArray<int32> Nodes;
            for(const auto& Room:Plan.Items)if(Room.IsRoom())
            {
                if(Spawn && Inside(Via,Room)&&Room.Z<=Via.Z&&Room.Top()>Via.Z)
                    Pending.Add(Room.Id);
                else if(Step && XY(Via,Room)&&(Room.Z==Via.Z||Room.Z==Via.Top()))Nodes.Add(Room.Id);
                else if(Via.IsOpening()&&Side(Via,Room))Nodes.Add(Room.Id);
            }
            for(int32 Node:Nodes)Adjacent.FindOrAdd(Node).Append(Nodes);
        }
        while(Pending.Num())
        {
            int32 Node=Pending.Pop();
            if(Seen.Contains(Node))continue;
            Seen.Add(Node);
            if(auto* More=Adjacent.Find(Node))Pending.Append(*More);
        }
        for(const auto& Room:Plan.Items)
            if(Room.IsRoom()&&!Seen.Contains(Room.Id))Flag(Room,TEXT("No door or stair route from start"));
    }
    return Out;
}
FString FMillSession::Directory(){return FPaths::ProjectSavedDir()/TEXT("FactoryBuilder/Plans");}
bool FMillSession::ValidKey(const FString& Key)
{
    if(Key.IsEmpty()||Key.Len()>64||Key!=Key.TrimStartAndEnd())return false;
    for(TCHAR C:Key) if(!FChar::IsAlnum(C)&&C!='_'&&C!='-'&&C!=' ')return false;
    return true;
}
TArray<FString> FMillSession::Documents()
{
    TArray<FString> Result;
    IFileManager::Get().FindFiles(Result,*(Directory()/TEXT("*.json")),true,false);
    for(FString& F:Result)F=FPaths::GetBaseFilename(F);
    Result.RemoveAll([](const FString& S){return S.StartsWith(TEXT("_"));});Result.Sort();return Result;
}
bool FMillSession::Save(const FString& Key,bool bBackup) const
{
    if(!ValidKey(Key)||Plan.Items.Num()>10000)return false;
    FString Body;
    if(!FJsonObjectConverter::UStructToJsonObjectString(Plan,Body))return false;
    auto& Files=IFileManager::Get();
    const FString Root=Directory(),Path=Root/(Key+TEXT(".json")),Temp=Path+TEXT(".tmp");
    Files.MakeDirectory(*Root,true);
    if(!FFileHelper::SaveStringToFile(Body,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
    if(bBackup&&Files.FileExists(*Path)&&Files.Copy(*(Path+TEXT(".bak")),*Path)!=COPY_OK)return false;
    return Files.Move(*Path,*Temp,true);
}
bool FMillSession::Load(const FString& Key,bool Backup)
{
    if(!ValidKey(Key))return false;
    FMillPlan Data;
    FString Body,Why;
    TSharedPtr<FJsonObject> Root;
    if(!FFileHelper::LoadFileToString(Body,*(Directory()/(Key+(Backup?TEXT(".json.bak"):TEXT(".json")))))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Body),Root)||!Root)return false;
    int32 Version;
    if(!Root->TryGetNumberField(TEXT("version"),Version))return false;
    if(Version==2)
    {
        // Old free ducts must never punch holes just because they touch a wall.
        const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
        if(!Root->TryGetArrayField(TEXT("items"),Items)||Items->Num()>10000)return false;
        for(const auto& Value:*Items)
        {
            if(!Value||Value->Type!=EJson::Object)return false;
            const auto Item=Value->AsObject();
            Item->SetBoolField(TEXT("bMounted"),false);
            Item->SetNumberField(TEXT("lift"),0);
        }
    }
    if(Version==2||Version==3)
    {
        const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
        if(!Root->TryGetArrayField(TEXT("items"),Items)||Items->Num()>10000)return false;
        for(const auto& Value:*Items)
        {
            if(!Value||Value->Type!=EJson::Object)return false;
            Value->AsObject()->SetNumberField(TEXT("groupId"),0);
            Value->AsObject()->SetArrayField(TEXT("outline"),TArray<TSharedPtr<FJsonValue>>{});
        }
        Root->SetNumberField(TEXT("version"),4);
    }
    if(!FJsonObjectConverter::JsonObjectToUStruct(Root.ToSharedRef(),&Data,0,0,true)||
       Data.Version!=4 || !Data.Floors.Contains(0)||Data.Items.Num()>10000||Data.NextId<1||Data.NextId>100000000)return false;
    TSet<int32> Seen;
    int32 StartCount=0;
    int32 Last=-100001;
    for(auto F:Data.Floors){if(F<=Last||F>100000)return false;Last=F;}
    for(const auto& I:Data.Items)
    {
        if(I.Id<=0||I.Id>=Data.NextId||Seen.Contains(I.Id)||!Validate(Data,I,Why))return false;
        if(I.Kind==TEXT("Start")&&++StartCount>1)return false;
        Seen.Add(I.Id);
    }
    Remember();ClearSelection();Plan=MoveTemp(Data);Z=0;Selected=0;Tool=TEXT("Select");
    if(Key!=TEXT("_Recovery"))Document=Backup||Key.StartsWith(TEXT("_"))?FString():Key;
    Done(TEXT("Opened ")+Key);return true;
}
void FMillSession::Recover()
{
    Document.Empty();
    if(!Load(TEXT("_Recovery")))
    {
        const FString File=Directory()/TEXT("_Recovery.json");
        if(IFileManager::Get().FileExists(*File))
        {
            const FString BadFile=Directory()/TEXT("Recovery-")+FGuid::NewGuid().ToString()+TEXT(".bak");
            if(!IFileManager::Get().Copy(*BadFile,*File))Message=TEXT("Unreadable recovery preserved as a backup. Open a named plan.");
            else {bTesting=true;Message=TEXT("Unreadable recovery. Auto-save paused to avoid overwriting it.");}
            return;
        }
        Example();
    }
    Past.Reset();Future.Reset();
}

void FMillSession::Extend(int32 Dir)
{
    if(!Current()||!Current()->IsRoom())return;
    FMillPlan Next=Plan;
    const auto A=*Current();
    FMillItem B=A;
    B.Name=TEXT("Room"); B.Id=Next.NextId++;B.H=Rise();
    const bool V=Dir%2==0;
    if(V)B.X+=Dir==0?B.W:-B.W;
    else B.Y+=Dir==1?B.D:-B.D;
    FMillItem O;O.Id=Next.NextId++;O.Z=A.Z;O.Kind=O.Name=TEXT("Door");
    O.H=FMath::Min(240,FMath::Min(A.H,B.H)-20);
    const int32 Width=FMath::Min(160,(V?A.D:A.W)-40);
    O.W=V?0:Width;O.D=V?Width:0;
    O.X=V?FMath::Max(A.X,B.X):A.X+(A.W-O.W)/2;
    O.Y=V?A.Y+(A.D-O.D)/2:FMath::Max(A.Y,B.Y);
    Next.Items.Add(B);
    if(!Plan.Items.ContainsByPredicate([&](const auto& K){return K.IsOpening()&&K.Z==A.Z&&Side(K,A)&&Side(K,B);}))
        Next.Items.Add(O);
    Change(MoveTemp(Next),B.Id,TEXT("Attached a room with a shared opening. Drag the outside edge to resize."));
}
void FMillSession::Widen()
{
    if(!Current()||!Current()->IsOpening())return;
    auto I=*Current();
    int32 Lo=-1000000, Hi=1000000, Height=50000;
    for(const auto& R:Plan.Items)if(Side(I,R))
    {
        Lo=FMath::Max(Lo,(I.W?R.X:R.Y)+20);
        Hi=FMath::Min(Hi,(I.W?R.Right():R.Bottom())-20);
        Height=FMath::Min(Height,R.Top()-I.Z-20);
    }
    if(I.W){I.X=Lo;I.W=Hi-Lo;}else{I.Y=Lo;I.D=Hi-Lo;}
    I.Kind=TEXT("Gate");I.Name=TEXT("Passage");I.H=Height;
    Commit(I);
}
void FMillSession::Mirror()
{
    if(Multi()){Bulk(TEXT("Mirror"));return;}
    if(!Current()||!Current()->IsRoom())return;
    const auto A=*Current(); FMillPlan Next=Plan;
    if(!CarriesGroup(A)){Say(TEXT("Ungroup linked items before mirroring this room."));return;}
    for(auto& P:Next.Items)if(!P.IsRoom()&&!P.IsOpening()&&P.Z==A.Z&&Inside(P,A))
    {
        P.X=A.X+(A.Right()-P.Right());
        if(P.Kind!=TEXT("DuctRun")&&P.Turn%2==0)P.Turn=(P.Turn+2)%4;
    }
    Change(MoveTemp(Next),A.Id,TEXT("Mirrored contents. Wall connections stay in place."));
}
void FMillSession::RemoveLevel()
{
    if(Z==0 || Plan.Items.ContainsByPredicate([&](const auto& I){return I.Z==Z;}))
    {Say(TEXT("Only empty levels other than ground can be removed."));return;}
    Remember();Plan.Floors.Remove(Z);Z=0;Selected=0;Tool=TEXT("Select");Done(TEXT("Empty level removed."));
}
