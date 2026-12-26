#include "SMillStudio.h"
#include "MillShape.h"
#include "SMillCanvas.h"
#include "SMillOrbit.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "SMillSection.h"
#include "MillCatalog.h"
#include "MillControls.h"
#include "MillPresets.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Misc/MessageDialog.h"
#include "HAL/FileManager.h"

namespace MillUI
{
using W=TSharedRef<SWidget>;
using Action=TFunction<void()>;
const FLinearColor Ground(FColor(16,23,29)), PanelBG(FColor(25,35,43)), Raised(FColor(40,54,64)),
    Ink(FColor(228,237,240)), Muted(FColor(156,180,192)), Mint(FColor(134,224,205)), Amber(FColor(255,192,109));
W Label(const FString& Text,int32 Size=10,FLinearColor Color=Ink,bool Bold=false,bool Wrap=false)
{
    return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color).AutoWrapText(Wrap)
        .Font(FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),Size));
}
W Tint(W Body,FLinearColor Color=PanelBG,FMargin Padding=FMargin(0))
{
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Color).Padding(Padding)[Body];
}
W Button(FString Text,Action Act,int32 Style=0,FString Tip=FString(),FString Icon=FString())
{
    auto Row=SNew(SHorizontalBox);
    const auto Color=Style==1||Style==2?Ground:Ink;
    if(!Icon.IsEmpty())
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,7,0)
        [SNew(SBox).WidthOverride(15).HeightOverride(15)[SNew(SImage).Image(FAppStyle::GetBrush(FName(*Icon))).ColorAndOpacity(Color)]];
    Row->AddSlot().FillWidth(1).VAlign(VAlign_Center).HAlign(Icon.IsEmpty()?HAlign_Center:HAlign_Left)
        [Label(Text,10,Color,Style!=0)];
    return SNew(SButton).ButtonStyle(FAppStyle::Get(),TEXT("SimpleButton"))
        .ContentPadding(1).ToolTipText(FText::FromString(Tip.IsEmpty()?Text:Tip))
        .OnClicked_Lambda([Fn=MoveTemp(Act)](){Fn();return FReply::Handled();})
        [Tint(Row,Style==1?Mint:Style==2?Amber:Style==3?FLinearColor(FColor(43,83,84)):Raised,FMargin(9,6))];
}
W Heading(const FString& Title)
{
    return Tint(Label(Title.ToUpper(),9,Mint,true),PanelBG,FMargin(1,13,0,6));
}
void Line(TSharedPtr<SVerticalBox> Box,W Widget,float Gap=2)
{
    Box->AddSlot().AutoHeight().Padding(0,0,0,Gap)[Widget];
}
W Pair(W A,W B)
{
    return SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,2,0)[A]+SHorizontalBox::Slot().FillWidth(1)[B];
}
void Cell(TSharedPtr<SHorizontalBox> Row,W Widget,float Gap=3)
{
    Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,Gap,0)[Widget];
}
void Space(TSharedPtr<SHorizontalBox> Row)
{
    Row->AddSlot().FillWidth(1)[SNew(SSpacer)];
}
FString M(int32 Cm){return FString::Printf(TEXT("%.2f"),Cm/100.);}
FString ControlsPath(){return FPaths::ProjectSavedDir()/TEXT("FactoryBuilder/Controls.ini");}
FString LevelName(const FMillPlan& Plan,int32 Z)
{
    int32 N=Plan.Floors.IndexOfByKey(Z)-Plan.Floors.IndexOfByKey(0);
    return N==0?TEXT("G"):FString::Printf(TEXT("%s%d"),N<0?TEXT("B"):TEXT("L"),FMath::Abs(N));
}
}
using namespace MillUI;

void SMillStudio::Construct(const FArguments& Args)
{
    S=Args._Session;BuildPlan=Args._Build;FileName=S->Document.IsEmpty()?TEXT("Untitled"):S->Document;
    Controls=MakeShared<FMillControls>();
    if(!S->bTesting&&IFileManager::Get().FileExists(*ControlsPath()))
    {
        FConfigFile Ini;
        Ini.Read(ControlsPath());
        Controls->Load(Ini);
    }
    auto Header=SNew(SHorizontalBox);
    Cell(Header,Tint(Label(TEXT(" TH "),13,Ground,true),Mint,FMargin(4,5)),10);
    Cell(Header,SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Label(TEXT("Factory Builder"),14,Ink,true)]
        +SVerticalBox::Slot().AutoHeight()[Label(TEXT("THALOS ONE    /    0.3"),8,Muted,true)],22);
    Cell(Header,Button(TEXT("Plans"),[this]{Panel=EPanel::Files;Inspect();},0,TEXT("New, sample, save and open plans"),TEXT("Icons.FolderOpen")));
    Cell(Header,Button(TEXT("Save"),[this]{SavePlan();},0,TEXT("Save a named plan    Ctrl+S"),TEXT("Icons.Save")));
    Cell(Header,Button(TEXT("Undo"),[this]{S->Undo();},0,TEXT("Undo layout change    Ctrl+Z")));
    Cell(Header,Button(TEXT("Redo"),[this]{S->Redo();},0,TEXT("Redo    Ctrl+Y")));
    Space(Header);
    Cell(Header,Button(TEXT("Controls"),[this]{ToggleControls();},0,TEXT("Adjust 3D camera direction and sensitivity")));
    Cell(Header,Button(TEXT("Help"),[this]{Panel=EPanel::Help;Inspect();}));
    Cell(Header,Button(TEXT("Validate"),[this]{Panel=EPanel::Checks;Inspect();}));
    Cell(Header,Button(TEXT("Build 3D"),[this]{BuildPlan(false);},3,TEXT("Generate editable preview map and switch to Unreal")));
    Cell(Header,Button(TEXT("Walk"),[this]{BuildPlan(true);},1,TEXT("Build and play. Esc returns to the plan."),TEXT("Icons.Play")));
    auto Left=SNew(SVerticalBox);
    Line(Left,Heading(TEXT("Toolbox")));
    Line(Left,SNew(SSearchBox).HintText(FText::FromString(TEXT("Find tools and objects")))
        .OnTextChanged_Lambda([this](const FText& T){Filter=T.ToString();Library();}),4);
    Left->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[SAssignNew(Tools,SVerticalBox)]];
    auto Strip=SNew(SHorizontalBox);
    Cell(Strip,SAssignNew(Modes,SHorizontalBox),9);
    Cell(Strip,Button(TEXT("- Floor"),[this]{S->Storey(S->Plan.Floors[0]-400);},0,TEXT("Add a basement below the lowest floor")));
    Strip->AddSlot().FillWidth(1)[SNew(SScrollBox).Orientation(Orient_Horizontal)
        +SScrollBox::Slot()[SAssignNew(Levels,SHorizontalBox)]];
    Cell(Strip,Button(TEXT("+ Floor"),[this]{S->Storey(S->Plan.Floors.Last()+400);},0,TEXT("Add a floor 4 m above the highest level")));
    Cell(Strip,Button(TEXT("Fit"),[this]{FrameAll();FocusPlan();},0,TEXT("Frame the entire building    F")));
    auto Bar=SNew(SHorizontalBox);
    Bar->AddSlot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).ColorAndOpacity(Amber)
        .Text_Lambda([this]{return FText::FromString(S->Message);}).AutoWrapText(true)];
    Cell(Bar,SNew(STextBlock).ColorAndOpacity(Muted).Text_Lambda([this]{
        return FText::FromString(FString::Printf(TEXT("%d objects    /    %d levels    /    %s"),S->Plan.Items.Num(),S->Plan.Floors.Num(),*S->Tool));}));
    ChildSlot[Tint(SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Tint(Header,PanelBG,FMargin(14,10))]
        +SVerticalBox::Slot().FillHeight(1).Padding(0,2)
        [SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(206)[Tint(Left,PanelBG,FMargin(10,0,8,7))]]
        +SHorizontalBox::Slot().FillWidth(1).Padding(2,0)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Tint(Strip,PanelBG,FMargin(6,5))]
        +SVerticalBox::Slot().FillHeight(1)
        [SAssignNew(Views,SWidgetSwitcher)
        +SWidgetSwitcher::Slot()[SAssignNew(Canvas,SMillCanvas).Session(S)]
        +SWidgetSwitcher::Slot()[SAssignNew(Orbit,SMillOrbit).Session(S).Controls(Controls)]]]
        +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(245)
        [Tint(SAssignNew(Scroll,SScrollBox)+SScrollBox::Slot()[SAssignNew(Inspector,SVerticalBox)],PanelBG,FMargin(12,0,8,10))]]]
        +SVerticalBox::Slot().AutoHeight()[Tint(Bar,PanelBG,FMargin(16,9))],Ground)];
    S->Refresh=[Weak=SharedThis(this).ToWeakPtr()](){if(auto P=Weak.Pin())P->Update();};
    Update();
}

void SMillStudio::Update()
{
    if(bUpdating)return;
    TGuardValue<bool> Guard(bUpdating,true);
    Panel=EPanel::Item;
    Library();Floors();Inspect();Canvas->Invalidate(EInvalidateWidgetReason::Paint);
    Orbit->Invalidate(EInvalidateWidgetReason::Paint);
}
void SMillStudio::FrameAll(){Canvas->Fit();Orbit->Fit();}
void SMillStudio::FocusPlan()
{
    if(bSpatial)FSlateApplication::Get().SetKeyboardFocus(Orbit);
    else FSlateApplication::Get().SetKeyboardFocus(Canvas);
}
void SMillStudio::SwitchView(bool Spatial)
{
    if(bSpatial==Spatial)return;
    const bool KeepControls=Panel==EPanel::Controls;
    Orbit->Cancel();
    bSpatial=Spatial;
    Views->SetActiveWidgetIndex(Spatial?1:0);
    S->Say(Spatial?TEXT("3D    /    Edit the active level. Pull H to change height. Right drag to orbit."):
        TEXT("Plan    /    Top view. Tab switches to 3D."));
    if(KeepControls)ToggleControls();
    else FocusPlan();
}
void SMillStudio::Floors()
{
    Modes->ClearChildren();
    Cell(Modes,Button(TEXT("Plan"),[this]{SwitchView(false);},!bSpatial?1:0,TEXT("Top view    Tab")),1);
    Cell(Modes,Button(TEXT("3D"),[this]{SwitchView(true);},bSpatial?1:0,TEXT("3D line editor    Tab")),1);
    if(bSpatial)Cell(Modes,Button(bSolo?TEXT("Solo"):TEXT("All"),[this]{
        bSolo=!bSolo;Orbit->Isolate(bSolo);Floors();FocusPlan();
    },bSolo?2:0,TEXT("Toggle all levels or isolate the active one")));
    Cell(Modes,Button(S->bDock?TEXT("Dock on"):TEXT("Dock off"),[this]{
        S->bDock=!S->bDock;Floors();FocusPlan();
    },S->bDock?3:0,TEXT("Align edges, landings and belt ends. Hold Alt to bypass alignment.")));
    Levels->ClearChildren();
    for(int32 At:S->Plan.Floors)
    {
        const FString Name=LevelName(S->Plan,At);
        Cell(Levels,Button(At==S->Z?Name+TEXT("   ")+M(At)+TEXT(" m"):Name,[this,At]{S->Storey(At);FocusPlan();},
            At==S->Z?1:0,M(At)+TEXT(" m")));
    }
}

void SMillStudio::Library()
{
    Tools->ClearChildren();
    FString Group;
    const auto* Selected=S->Current();
    const FString& Active=Selected?Selected->Kind:S->Tool;
    auto WallTool=[](const FString& Kind){return Kind==TEXT("Vent")||Kind==TEXT("Ladder");};
    auto Tool=[&](FString Category,FString Kind,FString Title,FString Icon=TEXT("ClassIcon.StaticMeshActor"))
    {
        if(!Filter.IsEmpty()&&!(Title+Kind+Category).Contains(Filter))return;
        if(Category!=Group){Line(Tools,Heading(Category));Group=Category;}
        Line(Tools,Button(Title,[this,Kind]{S->Use(Kind);FocusPlan();},S->Tool==Kind?1:0,Title,Icon),1);
        if(bSpatial&&Kind==Active&&WallTool(Kind))
        {
            const bool Mounted=Selected&&Selected->bMounted;
            const TCHAR* Tip=Mounted?TEXT("Slide along the wall. Hold Shift and drag to detach."):
                Kind==TEXT("Vent")?TEXT("Snap to a room wall to cut an opening. Hold Shift to place freely."):
                TEXT("Snap to a room wall. Hold Shift to place freely.");
            Line(Tools,Tint(Label(Tip,9,Mint,false,true),Raised,FMargin(8,6)),4);
        }
    };
    Tool(TEXT("Structure"),TEXT("Select"),TEXT("Select & move"),TEXT("Icons.Edit"));
    Tool(TEXT("Structure"),TEXT("Room"),TEXT("Draw room"),TEXT("Icons.Plus"));
    Tool(TEXT("Structure"),TEXT("Polygon"),TEXT("Polygon room"),TEXT("Icons.Plus"));
    Tool(TEXT("Structure"),TEXT("Door"),TEXT("Door"));
    Tool(TEXT("Structure"),TEXT("Gate"),TEXT("Industrial gate"));
    Tool(TEXT("Structure"),TEXT("Window"),TEXT("Window"));
    Tool(TEXT("Structure"),TEXT("Partition"),TEXT("Interior wall"));
    for(const auto& P:MillCatalog())
        if(WallTool(P.Kind))Tool(P.Group,P.Kind,P.Label);
    Tool(TEXT("Access"),TEXT("Route"),TEXT("Route vents"));
    Tool(TEXT("Access"),TEXT("Stair"),TEXT("Stairs"));
    Tool(TEXT("Access"),TEXT("Deck"),TEXT("Walkway"));
    Tool(TEXT("Access"),TEXT("Shaft"),TEXT("Shaft"));
    Tool(TEXT("Access"),TEXT("Start"),TEXT("Player start"),TEXT("Icons.Play"));
    for(const auto& P:MillCatalog())
        if(!WallTool(P.Kind)&&P.Group==TEXT("Access"))Tool(P.Group,P.Kind,P.Label);
    for(const auto& P:MillPresets())Tool(TEXT("Room presets"),P.Label,P.Label,TEXT("Icons.Plus"));
    for(const auto& P:MillCatalog())
        if(P.Group!=TEXT("Access"))Tool(P.Group,P.Kind,P.Label);
}

void SMillStudio::Inspect()
{
    Inspector->ClearChildren();
    if(Panel==EPanel::Controls){InspectControls();return;}
    if(Panel!=EPanel::Item)
    {
        Line(Inspector,Heading(TEXT("Project")));
        Line(Inspector,Button(TEXT("Back to properties"),[this]{Panel=EPanel::Item;Inspect();}));
        Scroll->ScrollToStart();
    }
    if(Panel==EPanel::Files){Files();return;}
    if(Panel==EPanel::Checks){Checks();return;}
    if(Panel==EPanel::Help)
    {
        Line(Inspector,Heading(TEXT("Plan and 3D")));
        Line(Inspector,Label(TEXT("Tab switches views. In 3D, right drag orbits, middle drag pans and wheel zooms. Open Controls to invert axes or adjust speed. Choose a floor, then click All to isolate it. Drag a door along its wall. Pull H to raise a room or shaft. The square at its base resizes it."),10,Ink,false,true));
        Line(Inspector,Heading(TEXT("Explore")));
        Line(Inspector,Label(TEXT("Walk starts with unlimited stamina. F1 opens the Builder menu. G toggles God mode. R returns to the start."),10,Ink,false,true));
        Line(Inspector,Heading(TEXT("Build a floor")));
        Line(Inspector,Label(TEXT("Draw room: drag two corners. Rooms snap to the grid. Join matching edges and click Door on their shared line. Drag the amber opening to move it."),10,Ink,false,true));
        Line(Inspector,Heading(TEXT("Build upwards")));
        Line(Inspector,Label(TEXT("Pull the H grip to change height. Stack above roof creates the next room. Draw stairs on the lower floor from the foot to the upper landing. For 4 m rise use at least 7.1 m length. Walkways sit at the active floor height."),10,Ink,false,true));
        Line(Inspector,Heading(TEXT("Sets and routes")));
        Line(Inspector,Label(TEXT("Ctrl + click adds or removes items. Ctrl + G groups. Ctrl + Shift + G releases. Alt ignores docking. Route vents joins two points, even across floors. E grabs a ladder, W and S climb. Plans opens the Loop study."),10,Ink,false,true));
        Line(Inspector,Heading(TEXT("Navigation")));
        Line(Inspector,Label(TEXT("Middle drag   Pan\nRight drag   Pan in Plan\nWheel   Zoom\nF   Fit building\nEsc   Select / cancel\nR   Rotate\nCtrl+D   Duplicate\nDelete   Remove\nCtrl+Z / Y   Undo / redo"),10,Ink));
        Line(Inspector,Heading(TEXT("Preview")));
        Line(Inspector,Label(TEXT("Set Player start on clear ground. Walk opens a play window. Esc returns here. Build 3D switches to the Unreal viewport. Use Tools > Factory Studio to return. Save the generated map under a new name. The plan remains separate."),10,Ink,false,true));
        return;
    }
    InspectItem();
}

void SMillStudio::ToggleControls()
{
    Panel=Panel==EPanel::Controls?EPanel::Item:EPanel::Controls;
    Inspect();
    Scroll->ScrollToStart();
    FocusPlan();
}

void SMillStudio::SaveControls()
{
    if(S->bTesting)return;
    FConfigFile Ini;
    Controls->Save(Ini);
    const FString Path=ControlsPath();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if(!Ini.Write(Path,false))S->Message=TEXT("Controls changed for this session only. Could not save preferences.");
}

void SMillStudio::InspectControls()
{
    Line(Inspector,Heading(TEXT("3D mouse controls")));
    Line(Inspector,Label(TEXT("Changes apply immediately to the 3D view and are saved locally for all plans."),10,Muted,false,true),10);
    auto Check=[this](const TCHAR* Name,bool FMillControls::* Flag)->W
    {
        return SNew(SCheckBox)
            .IsChecked_Lambda([this,Flag]{return (*Controls).*Flag?ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
            .OnCheckStateChanged_Lambda([this,Flag](ECheckBoxState State){
                (*Controls).*Flag=State==ECheckBoxState::Checked;
                SaveControls();
            })[Label(Name)];
    };
    auto CameraAction=[this](const TCHAR* Title,const TCHAR* Gesture,W Invert,float FMillControls::* Speed)
    {
        auto Card=SNew(SVerticalBox);
        auto Top=SNew(SHorizontalBox);
        Cell(Top,Label(Title,11,Mint,true));
        Space(Top);
        Cell(Top,Label(Gesture,9,Muted),0);
        Line(Card,Top,9);
        Line(Card,Invert,9);
        Line(Card,SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("Speed"),9,Muted)]
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(6,0)
            [SNew(SSlider).SliderHandleColor(Mint)
                .MinValue(FMillControls::MinSpeed).MaxValue(FMillControls::MaxSpeed)
                .StepSize(.05f).MouseUsesStep(true)
                .Value_Lambda([this,Speed]{return (*Controls).*Speed;})
                .OnMouseCaptureBegin_Lambda([this]{bAdjustingSpeed=true;})
                .OnMouseCaptureEnd_Lambda([this]{bAdjustingSpeed=false;SaveControls();})
                .OnValueChanged_Lambda([this,Speed](float Value){
                    (*Controls).*Speed=Value;
                    if(!bAdjustingSpeed)SaveControls();
                })]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(39).HAlign(HAlign_Right)
                [SNew(STextBlock).ColorAndOpacity(Ink).Text_Lambda([this,Speed]{
                    return FText::FromString(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(100.f*((*Controls).*Speed))));
                })]],0);
        Line(Inspector,Tint(Card,Raised,FMargin(10,9)),6);
    };
    CameraAction(TEXT("Orbit"),TEXT("Right drag"),
        Pair(Check(TEXT("Invert X"),&FMillControls::bInvertOrbitX),Check(TEXT("Invert Y"),&FMillControls::bInvertOrbitY)),
        &FMillControls::OrbitSpeed);
    CameraAction(TEXT("Pan"),TEXT("Middle drag"),
        Pair(Check(TEXT("Invert X"),&FMillControls::bInvertPanX),Check(TEXT("Invert Y"),&FMillControls::bInvertPanY)),
        &FMillControls::PanSpeed);
    CameraAction(TEXT("Zoom"),TEXT("Scroll wheel"),Check(TEXT("Invert wheel"),&FMillControls::bInvertZoom),
        &FMillControls::ZoomSpeed);
    Line(Inspector,Pair(Button(TEXT("Reset"),[this]{*Controls=FMillControls{};SaveControls();},0,
            TEXT("Restore all 3D mouse directions and speeds")),
        Button(TEXT("Done"),[this]{ToggleControls();},1)));
}

void SMillStudio::InspectItem()
{
    auto Hint=[this](FString T){Line(Inspector,Label(T,10,Muted,false,true),5);};
    auto Number=[this](FString Title,int32 Value,TFunction<void(int32)> Changed)
    {
        Line(Inspector,SNew(SHorizontalBox)
        +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Title,10,Muted)]
        +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(86)
        [SNew(SEditableTextBox).Text(FText::FromString(M(Value))).SelectAllTextWhenFocused(true)
            .OnTextCommitted_Lambda([this,Changed,Value](const FText& T,ETextCommit::Type How){
                FString N=T.ToString().Replace(TEXT(","),TEXT("."));
                if(How==ETextCommit::OnCleared||bUpdating||N==M(Value))return;
                double V;
                if(!LexTryParseString(V,*N)||!FMath::IsFinite(V)||FMath::Abs(V)>5000) {S->Say(TEXT("Enter a number in metres."));return;}
                Changed(FMath::RoundToInt(V*100));
            })]]
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("  m "),9,Muted)],4);
    };
    if(S->Tool==TEXT("Polygon"))
    {
        Line(Inspector,Heading(FString::Printf(TEXT("Outline    /    %d corners"),S->Sketch.Num())));
        Hint(TEXT("Click each corner. Close on the first point or press Enter. Doors and vents need a straight X or Y wall."));
        Line(Inspector,Pair(Button(TEXT("Finish"),[this]{S->Point({},true);FocusPlan();},1),
            Button(TEXT("Back"),[this]{S->InlineKey(EKeys::BackSpace,false,false);FocusPlan();})));
        Line(Inspector,Heading(TEXT("Quick shapes")));
        Line(Inspector,Pair(Button(TEXT("L room"),[this]{S->PolygonPreset(false);FrameAll();FocusPlan();}),
            Button(TEXT("U room"),[this]{S->PolygonPreset(true);FrameAll();FocusPlan();})));
    }
    else if(S->Tool==TEXT("Route"))
    {
        Line(Inspector,Heading(S->RouteStart?TEXT("Pick next end"):TEXT("Start a vent route")));
        Number(TEXT("Sill height"),S->RouteLift,[this](int32 V){S->RouteLift=FMath::Clamp(V,0,5000);S->Notify();FocusPlan();});
        Hint(TEXT("Click two points. Switch floor or change sill between clicks for a riser. Start on a run to branch. Use a straight section through a wall to cut it."));
        Line(Inspector,Pair(Button(TEXT("New branch"),[this]{S->Use(TEXT("Route"));FocusPlan();},3),
            Button(TEXT("Finish"),[this]{S->Use(TEXT("Select"));FocusPlan();},1)));
    }
    else if(S->Multi())
    {
        Line(Inspector,Heading(FString::Printf(TEXT("%d selected"),S->Picked.Num())));
        Hint(TEXT("Ctrl + click toggles members. Drag the selection or use arrow keys. Shift + arrow moves 10 cm."));
        Line(Inspector,Pair(Button(TEXT("Group"),[this]{S->Group(false);FocusPlan();},1),
            Button(TEXT("Ungroup"),[this]{S->Group(true);FocusPlan();})));
        Line(Inspector,Pair(Button(TEXT("Turn 90°"),[this]{S->Rotate();}),Button(TEXT("Mirror"),[this]{S->Mirror();})));
        Line(Inspector,Pair(Button(TEXT("Copy"),[this]{S->Duplicate();FrameAll();}),Button(TEXT("Remove"),[this]{S->Remove();})));
    }
    else if(const auto* Sel=S->Current())
    {
        auto I=*Sel;
        Line(Inspector,Heading(I.Kind+FString::Printf(TEXT("    /    %03d"),I.Id)));
        Line(Inspector,SNew(SEditableTextBox).Text(FText::FromString(I.Name)).SelectAllTextWhenFocused(true)
            .OnTextCommitted_Lambda([this,I](const FText& T,ETextCommit::Type How)mutable{
                if(!bUpdating&&How!=ETextCommit::OnCleared&&!T.IsEmpty()&&I.Name!=T.ToString()&&S->Selected==I.Id)
                {I.Name=T.ToString();S->Commit(I);}
            }),9);
        auto Field=[&](FString Name,int32 FMillItem::* Member)
        {
            Number(Name,I.*Member,[this,I,Member](int32 Value)mutable{
                if(!S->Current()||S->Selected!=I.Id)return;
                auto Edit=*S->Current();
                // Length changes must not pull the back of a reversed duct off the wall.
                if(Edit.bMounted&&Edit.Turn==2&&Member==&FMillItem::W)Edit.X+=Edit.W-Value;
                if(Edit.bMounted&&Edit.Turn==3&&Member==&FMillItem::D)Edit.Y+=Edit.D-Value;
                Edit.*Member=Value;
                S->Commit(Edit);
            });
        };
        if(I.W&&!I.Polygon()&&I.Kind!=TEXT("DuctRun"))Field(TEXT("Width"),&FMillItem::W);
        if(I.D&&!I.Polygon()&&I.Kind!=TEXT("DuctRun"))Field(TEXT("Depth"),&FMillItem::D);
        if(I.Kind!=TEXT("Deck")&&I.Kind!=TEXT("DuctRun"))Field(I.Kind==TEXT("Stair")?TEXT("Rise"):TEXT("Height"),&FMillItem::H);
        Field(TEXT("X"),&FMillItem::X);Field(TEXT("Y"),&FMillItem::Y);
        if(I.bMounted)
        {
            const bool bVent=I.Kind==TEXT("Vent");
            if(bVent)Field(TEXT("Sill height"),&FMillItem::Lift);
            auto Mount=SNew(SHorizontalBox);
            Cell(Mount,Label(bVent?TEXT("Wall cut • linked"):TEXT("Wall mounted"),9,Mint,true));
            Space(Mount);
            Cell(Mount,Button(TEXT("Detach"),[this,Id=I.Id]{
                const auto* Current=S->Current();
                if(!Current||Current->Id!=Id||!Current->bMounted)return;
                auto Edit=*Current;
                Edit.bMounted=false;Edit.Lift=0;S->Commit(Edit);
            },0,bVent?TEXT("Close the wall opening and lower the vent to the floor"):TEXT("Detach from the wall")),0);
            Line(Inspector,Mount,5);
        }
        if(I.IsRoom())
        {
            Hint(FString::Printf(TEXT("%.1f m²    /    roof at %s m"),MillShape::Area(I)/10000.,*M(I.Top())));
            Line(Inspector,Button(TEXT("Stack above roof"),[this]{S->Stack();},1,TEXT("Create another room with this footprint on the roof")));
            if(I.Polygon())
                Hint(TEXT("Drag individual corners in Plan. Pull H in 3D for height. R rotates the room."));
            else
            {
            auto Edges=SNew(SHorizontalBox);
            const TCHAR* Dirs[]={TEXT("E"),TEXT("S"),TEXT("W"),TEXT("N")};
            Cell(Edges,Label(TEXT("Attach"),9,Muted),6);
            for(int32 D:{3,0,1,2})Edges->AddSlot().FillWidth(1)[Button(Dirs[D],[this,D]{S->Extend(D);FrameAll();},0,TEXT("Attach a matching room and shared door on this side"))];
            Line(Inspector,Edges);
            Line(Inspector,Pair(Button(TEXT("Split X"),[this]{S->Split(false);}),Button(TEXT("Split Y"),[this]{S->Split(true);})));
            Line(Inspector,Pair(Button(TEXT("Merge"),[this]{S->Join();},0,TEXT("Joins the first matching full edge and removes interior openings. Undo to reverse.")),
                Button(TEXT("Mirror"),[this]{S->Mirror();},0,TEXT("Mirror contents left to right. Keep wall openings."))));
            }
        }
        if(I.IsOpening())
        {
            Hint(TEXT("Drag along the wall. Both sides of a shared opening move together."));
            Line(Inspector,Button(TEXT("Open full span"),[this]{S->Widen();},3,TEXT("Open the shared span, leaving 20 cm corner posts.")));
        }
        else if(I.Kind!=TEXT("DuctRun"))
        {
            if(I.Kind==TEXT("Stair"))Hint(TEXT("Arrow points uphill. Landing included in length. Floor opening is automatic."));
            Line(Inspector,Pair(Button(I.bMounted?TEXT("Flip side"):TEXT("Turn 90°"),[this]{S->Rotate();},
                0,I.bMounted?TEXT("Flip to the room on the other side of the wall"):TEXT("Turn 90°")),
                Button(TEXT("Copy"),[this]{S->Duplicate();})));
        }
        if(I.Kind==TEXT("DuctRun"))Hint(TEXT("Use Route vents to extend a run. Risers connect openings but require separate climbing access."));
        if(I.Kind==TEXT("Ladder"))Hint(TEXT("Walk to the rungs. E grabs or releases. W climbs up and S climbs down."));
        if(I.GroupId)Line(Inspector,Button(TEXT("Ungroup"),[this]{S->Group(true);}));
        Line(Inspector,Button(TEXT("Remove"),[this]{S->Remove();}));
    }
    else
    {
        Line(Inspector,Heading(TEXT("Active tool")));
        Line(Inspector,Label(S->Tool,14,Ink,true));
        if(!bSpatial||(S->Tool!=TEXT("Vent")&&S->Tool!=TEXT("Ladder")))Hint(S->Message);
        if(S->Tool==TEXT("Select"))Hint(TEXT("Ctrl + click to select more. Ctrl + A selects this floor. Ctrl + G groups, Ctrl + Shift + G releases."));
        if(S->Tool!=TEXT("Select"))Line(Inspector,Button(TEXT("Turn 90°    /    R"),[this]{S->Rotate();}));
    }
    Line(Inspector,Heading(TEXT("Building section")));
    Line(Inspector,SNew(SMillSection).Session(S));
    Line(Inspector,Heading(TEXT("Plan settings")));
    auto Steps=SNew(SHorizontalBox);
    for(int32 Step:{10,25,50,100})
        Steps->AddSlot().FillWidth(1)[Button(FString::FromInt(Step),[this,Step]{S->Grid=Step;S->Say(FString::Printf(TEXT("Snap: %d cm"),Step));},S->Grid==Step?1:0)];
    Line(Inspector,Label(TEXT("Snap grid   /   cm"),9,Muted));
    Line(Inspector,Steps);
    Line(Inspector,Pair(Button(S->bGhost?TEXT("Ghost on"):TEXT("Ghost off"),[this]{S->bGhost=!S->bGhost;Update();},S->bGhost?3:0),
        Button(S->Plan.bRoofs?TEXT("Roofs on"):TEXT("Roofs off"),[this]{S->ToggleRoofs();},S->Plan.bRoofs?3:0)));
    Line(Inspector,Heading(TEXT("Elevations")));
    Number(TEXT("Go / add"),S->Z,[this](int32 V){S->Storey(V);});
    Hint(TEXT("Enter an elevation to add a custom level."));
    if(S->Z!=0) Line(Inspector,Button(TEXT("Remove empty level"),[this]{S->RemoveLevel();}));
    for(int32 N=S->Plan.Floors.Num()-1;N>=0;--N)
    {
        int32 At=S->Plan.Floors[N],Count=0;
        for(const auto& I:S->Plan.Items)if(I.IsRoom()&&I.Z<=At&&I.Top()>At)++Count;
        Line(Inspector,Button(FString::Printf(TEXT("%s     %s m      %d rooms"),*LevelName(S->Plan,At),*M(At),Count),
            [this,At]{S->Storey(At);},At==S->Z?3:0));
    }
}
void SMillStudio::SavePlan()
{
    if(Panel!=EPanel::Files && S->Document.IsEmpty()){Panel=EPanel::Files;Inspect();return;}
    if(!FMillSession::ValidKey(FileName)||FileName.StartsWith(TEXT("_")))
    {
        S->Message=TEXT("Use a name with letters, digits, spaces or hyphens.");
        Panel=EPanel::Files;Inspect();return;
    }
    if(FMillSession::Documents().Contains(FileName) && S->Document!=FileName &&
       FMessageDialog::Open(EAppMsgType::YesNo,FText::FromString(TEXT("Replace this existing plan?")))!=EAppReturnType::Yes)return;
    if(S->Save(FileName)){S->Document=FileName;S->Say(TEXT("Saved plan: ")+FileName);}
    else S->Say(TEXT("Save failed. Check folder permissions and free space."));
}
void SMillStudio::Files()
{
    Line(Inspector,Heading(TEXT("Plan name")));
    Line(Inspector,SNew(SEditableTextBox).Text(FText::FromString(FileName))
        .OnTextChanged_Lambda([this](const FText& V){FileName=V.ToString();}));
    Line(Inspector,Button(TEXT("Save named plan"),[this]{SavePlan();},1));
    Line(Inspector,Label(TEXT("Edits are also saved to a separate recovery file. Named plans are local to this project."),10,Muted,false,true));
    Line(Inspector,Heading(TEXT("Start fresh")));
    Line(Inspector,Button(TEXT("Blank plan"),[this]{FileName=TEXT("Untitled");S->Document.Empty();S->Blank();FrameAll();}));
    Line(Inspector,Button(TEXT("Foundry example"),[this]{FileName=TEXT("Foundry");S->Document.Empty();S->Example();FrameAll();}));
    Line(Inspector,Button(TEXT("Loop study"),[this]{S->Study();FileName=TEXT("Loop study");FrameAll();FocusPlan();},3,TEXT("Test two return routes through a press hall")));
    if(IFileManager::Get().FileExists(*(FMillSession::Directory()/TEXT("_BeforeReset.json"))))
        Line(Inspector,Button(TEXT("Restore before reset"),[this]{
            if(S->Load(TEXT("_BeforeReset"))){FileName=TEXT("Recovered");FrameAll();}
            else S->Say(TEXT("Could not restore the previous plan."));
        }));
    Line(Inspector,Heading(TEXT("Open a plan")));
    for(const FString& Key:FMillSession::Documents())
    {
        Line(Inspector,Button(Key,[this,Key]{
            if(S->Load(Key)){FileName=Key;FrameAll();}
            else S->Say(TEXT("Could not read the selected plan. Layout unchanged."));
        }));
        if(IFileManager::Get().FileExists(*(FMillSession::Directory()/(Key+TEXT(".json.bak")))))
            Line(Inspector,Button(TEXT("Restore prior copy"),[this,Key]{
                if(S->Load(Key,true)){FileName=Key;FrameAll();}
                else S->Say(TEXT("Could not read the backup. Layout unchanged."));
            },3));
    }
}
void SMillStudio::Checks()
{
    auto Issues=S->Issues();
    Line(Inspector,Heading(FString::Printf(TEXT("%d plan warnings"),Issues.Num())));
    Line(Inspector,Label(TEXT("Checks layout and local clearances. Walk the route to verify access."),10,Muted,false,true),12);
    for(const auto& Issue:Issues)
        Line(Inspector,SNew(SButton).OnClicked_Lambda([this,Issue]{
            if(auto* I=S->Plan.Find(Issue.Id)){S->Z=I->Z;S->Select(I->Id);FrameAll();}
            else S->Use(TEXT("Start"));
            return FReply::Handled();
        })[Label(Issue.Text,10,Amber,false,true)]);
}
FReply SMillStudio::OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    if(E.GetKey()==EKeys::Tab&&(Canvas->HasKeyboardFocus()||Orbit->HasKeyboardFocus()))
    {
        if(!Canvas->HasMouseCapture()&&!Orbit->HasMouseCapture())SwitchView(!bSpatial);
        return FReply::Handled();
    }
    return FReply::Unhandled();
}
FReply SMillStudio::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    if(E.IsControlDown()&&E.GetKey()==EKeys::S){SavePlan();return FReply::Handled();}
    return FReply::Unhandled();
}
