#pragma once
#include "MillSession.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"

class SMillCanvas;
class SScrollBox;

class SMillStudio final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SMillStudio) {}
        SLATE_ARGUMENT(TSharedPtr<FMillSession>,Session)
        SLATE_ARGUMENT(TFunction<void(bool)>,Build)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void Update();
    FReply OnKeyDown(const FGeometry&,const FKeyEvent&) override;
    TSharedPtr<SMillCanvas> Canvas;
private:
    TSharedPtr<FMillSession> S;
    TSharedPtr<SVerticalBox> Tools,Inspector;
    TSharedPtr<SHorizontalBox> Levels;
    TSharedPtr<SScrollBox> Scroll;
    FString Filter,FileName;
    TFunction<void(bool)> BuildPlan;
    enum class EPanel { Item,Files,Checks,Help };
    EPanel Panel=EPanel::Item;
    void Library();
    void Inspect();
    void InspectItem();
    void Files();
    void Checks();
    void Floors();
    void FocusPlan();
    void SavePlan();
    bool bUpdating=false;
};
