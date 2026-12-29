#include "FactoryGame.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace FactoryMenu
{
const FLinearColor Ink(.009f, .016f, .025f), Surface(.022f, .038f, .054f), Accent(.12f, .87f, .84f);
const FLinearColor Pale(.86f, .91f, .95f), Quiet(.43f, .56f, .64f);
const FSlateColorBrush White(FLinearColor::White);
const FButtonStyle ButtonStyle = FButtonStyle()
    .SetNormal(FSlateColorBrush(FLinearColor(.61f, .61f, .61f)))
    .SetHovered(FSlateColorBrush(FLinearColor::White))
    .SetPressed(FSlateColorBrush(Accent))
    .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));

TSharedRef<STextBlock> Label(const FString &Text, int Size, FLinearColor Color, bool Bold = false)
{
    return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color)
        .Font(FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular", Size));
}
FString Value(const FFactoryGame &Game, FName Action)
{
    if (Action == "fast") return Game.bFast ? TEXT("2×") : TEXT("1×");
    if (Action == "retro") return Game.RetroFilterName();
    if (Action == "retroOff") return TEXT("›");
    if (Action == "fisheye") return Game.Lens == 0 ? TEXT("Off") : Game.Lens == 1 ? TEXT("Original") : TEXT("Inverted");
    if (Action == "noise") return Game.bNoise ? TEXT("On") : TEXT("Off");
    if (Action == "vision") return Game.bVision ? TEXT("On") : TEXT("Off");
    if (Action == "lighting") return Game.bLighting ? TEXT("On") : TEXT("Off");
    if (Action == "lethal") return Game.bLethal ? TEXT("On") : TEXT("Off");
    if (Action == "peaceful") return Game.bPeaceful ? TEXT("On") : TEXT("Off");
    return Game.MenuValue(Action);
}
}

class SFactoryMenu final : public SCompoundWidget
{
  public:
    SLATE_BEGIN_ARGS(SFactoryMenu) {}
    SLATE_END_ARGS()

    void Construct(const FArguments &, TSharedRef<FFactoryGame> Owner)
    {
        using namespace FactoryMenu;
        Game = Owner;
        SAssignNew(Groups, SScrollBox).ConsumeMouseWheel(EConsumeMouseWheel::Always);
        SAssignNew(Actions, SScrollBox).ConsumeMouseWheel(EConsumeMouseWheel::Always);
        Heading = Label(TEXT(""), 16, Pale, true);
        SAssignNew(Close, SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).Cursor(EMouseCursor::Hand)
            .ButtonColorAndOpacity(Surface * 2).ContentPadding(FMargin(14, 8))
            .OnClicked_Lambda([Weak = Game] {
                if (auto G = Weak.Pin()) G->bCloseRequested = true;
                return FReply::Handled();
            })[Label(TEXT("Close   ×"), 12, Pale, true)];
        ChildSlot
        [
            SNew(SBorder).BorderImage(&White).BorderBackgroundColor(FLinearColor(0, .002f, .005f, .55f))
            .Padding(18)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    SNew(SBox).WidthOverride(746).HeightOverride(490)
                    [
                        SNew(SBorder).BorderImage(&White).BorderBackgroundColor(Ink).Padding(18)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 16)
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("Debug menu"), 19, Pale, true)]
                                + SHorizontalBox::Slot().FillWidth(1).Padding(16, 0).VAlign(VAlign_Center)
                                    [Label(Owner->Scenario.ToUpper(), 11, Accent, true)]
                                + SHorizontalBox::Slot().AutoWidth()[Close.ToSharedRef()]
                            ]
                            + SVerticalBox::Slot().FillHeight(1)
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().AutoWidth()
                                [
                                    SNew(SBox).WidthOverride(194)[Groups.ToSharedRef()]
                                ]
                                + SHorizontalBox::Slot().FillWidth(1).Padding(18, 0, 0, 0)
                                [
                                    SNew(SVerticalBox)
                                    + SVerticalBox::Slot().AutoHeight().Padding(8, 6, 0, 14)[Heading.ToSharedRef()]
                                    + SVerticalBox::Slot().FillHeight(1)[Actions.ToSharedRef()]
                                ]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(4, 12, 4, 0)
                                [Label(TEXT("Left click   Select        Mouse wheel   Scroll        F1   Return to game"), 11, Quiet)]
                        ]
                    ]
                ]
            ]
        ];
        for (int i = 0; i < Owner->Rows.Num(); ++i)
        {
            const auto &Row = Owner->Rows[i];
            if (i == 0 || Row.Group != Owner->Rows[i - 1].Group)
            {
                auto Tab = Button(i, true);
                Tab->SetContent(Label(Row.Group, 13, Pale, true));
                Tabs.Add(i, Tab);
                Groups->AddSlot().Padding(0, 0, 4, 4)[SNew(SBox).HeightOverride(40)[Tab]];
            }
            auto Entry = Button(i, false);
            auto Status = Label(TEXT(""), 13, Accent, true);
            Entry->SetContent(SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Row.Label, 13, Pale)]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Status]
                + SHorizontalBox::Slot().AutoWidth().Padding(12, 0, 0, 0).VAlign(VAlign_Center)
                [SNew(SBox).MinDesiredWidth(36).HAlign(HAlign_Right)[Label(Row.Key.GetDisplayName().ToString(), 10, Quiet)]]);
            Entries.Add(Entry);
            Values.Add(Status);
            Actions->AddSlot()[SNew(SBox).HeightOverride(46).Padding(0, 0, 4, 4)[Entry]];
        }
        Refresh(*Owner);
    }

    void Refresh(const FFactoryGame &Owner)
    {
        using namespace FactoryMenu;
        const FString &Group = Owner.Rows[Owner.Selected].Group;
        if (Last != Owner.Selected)
        {
            const bool Changed = Last < 0 || Group != Owner.Rows[Last].Group;
            Heading->SetText(FText::FromString(Group));
            for (auto &Tab : Tabs)
            {
                const bool Active = Owner.Rows[Tab.Key].Group == Group;
                Tab.Value->SetBorderBackgroundColor(Active ? FLinearColor(.026f,.28f,.32f) : Surface);
                if (Active && Changed)
                    Groups->ScrollDescendantIntoView(Tab.Value, false);
            }
            for (int i = 0; i < Entries.Num(); ++i)
            {
                Entries[i]->SetBorderBackgroundColor(i == Owner.Selected ? FLinearColor(.045f,.15f,.2f) : Surface * 2);
                Entries[i]->GetParentWidget()->SetVisibility(Owner.Rows[i].Group == Group ?
                    EVisibility::Visible : EVisibility::Collapsed);
            }
            if (Changed) Actions->ScrollToStart();
            Actions->ScrollDescendantIntoView(Entries[Owner.Selected], false);
            Last = Owner.Selected;
        }
        for (int i = 0; i < Entries.Num(); ++i)
            if (Owner.Rows[i].Group == Group)
            {
                FString Status = Value(Owner, Owner.Rows[i].Action);
                if (Values[i]->GetText().ToString() != Status)
                    Values[i]->SetText(FText::FromString(Status));
            }
    }

    TSharedPtr<SButton> Close;
    TMap<int, TSharedPtr<SButton>> Tabs;
    TArray<TSharedPtr<SButton>> Entries;
  private:
    TSharedRef<SButton> Button(int Index, bool Group)
    {
        return SNew(SButton).ButtonStyle(&FactoryMenu::ButtonStyle).IsFocusable(false)
            .Cursor(EMouseCursor::Hand).ContentPadding(FMargin(12, 0)).HAlign(HAlign_Fill).VAlign(VAlign_Center)
            .OnClicked_Lambda([Weak = Game, Index, Group] {
                if (auto G = Weak.Pin())
                {
                    if (Group) G->Selected = Index;
                    else G->ClickedRow = Index;
                }
                return FReply::Handled();
            });
    }
    int Last = -1;
    TWeakPtr<FFactoryGame> Game;
    TSharedPtr<SScrollBox> Groups, Actions;
    TSharedPtr<STextBlock> Heading;
    TArray<TSharedPtr<STextBlock>> Values;
};

void FFactoryGame::UpdateFilterNotice(bool Show)
{
    auto *Viewport = IsValid(World) ? World->GetGameViewport() : nullptr;
    if (Viewport && FilterNotice) Viewport->RemoveViewportWidgetContent(FilterNotice.ToSharedRef());
    FilterNotice.Reset();
    if (!Show || !Viewport || !FApp::CanEverRender()) return;
    FilterNoticeUntil = Time + 2.2;
    FilterNotice = SNew(SBox).Visibility(EVisibility::HitTestInvisible)
        .HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(24)
        [SNew(SBorder).BorderImage(&FactoryMenu::White).BorderBackgroundColor(FactoryMenu::Ink).Padding(FMargin(14,8))
            [FactoryMenu::Label(FString::Printf(TEXT("PG UP / DN     %s     |     END   Off"), RetroFilterName()),
                                12, FactoryMenu::Accent, true)]];
    Viewport->AddViewportWidgetContent(FilterNotice.ToSharedRef());
}

void FFactoryGame::CloseMenu()
{
    if (FilterNotice) UpdateFilterNotice(false);
    bOpen = bCloseRequested = false;
    ClickedRow = INDEX_NONE;
    if (!bMenuInput) return;
    if (MenuWidget && IsValid(World) && World->GetGameViewport())
        World->GetGameViewport()->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
    MenuWidget.Reset();
    if (IsValid(Player))
    {
        Player->SetIgnoreLookInput(false);
        Player->SetIgnoreMoveInput(false);
        Player->SetShowMouseCursor(false);
        if (FApp::CanEverRender() && IsValid(World) && !World->bIsTearingDown)
            Player->SetInputMode(FInputModeGameOnly());
    }
    bMenuInput = false;
}

void FFactoryGame::SyncMenu()
{
    if (!bOpen || HasDied())
    {
        if (bMenuInput || bCloseRequested) CloseMenu();
        return;
    }
    if (!bMenuInput)
    {
        bMenuInput = true;
        Player->SetIgnoreLookInput(true);
        Player->SetIgnoreMoveInput(true);
        if (auto *Viewport = World->GetGameViewport(); Viewport && FApp::CanEverRender())
        {
            SAssignNew(MenuWidget, SFactoryMenu, AsShared());
            Viewport->AddViewportWidgetContent(MenuWidget.ToSharedRef(), 100);
            Player->SetShowMouseCursor(true);
            Player->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
                .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        }
    }
    if (MenuWidget) MenuWidget->Refresh(*this);
}

#if !UE_BUILD_SHIPPING
void FFactoryGame::TestMenuClick(int Row, bool Group)
{
    if (!MenuWidget) return;
    if (Row == INDEX_NONE) MenuWidget->Close->SimulateClick();
    else if (Group) MenuWidget->Tabs.FindChecked(Row)->SimulateClick();
    else MenuWidget->Entries[Row]->SimulateClick();
}
#endif
