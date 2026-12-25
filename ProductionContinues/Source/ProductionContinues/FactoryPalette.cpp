#if WITH_EDITOR
#include "CoreMinimal.h"
#include "FactoryBuilder.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "IPythonScriptPlugin.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBox.h"
#include "HAL/IConsoleManager.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace BuilderTab
{
const FName Name(TEXT("FactoryBuilder"));
IConsoleObject* Command = nullptr;

FText CurrentSelection()
{
    if (!GEditor || GEditor->PlayWorld) return FText::FromString(TEXT("Stop Play to edit your level."));
    USelection* Selected = GEditor->GetSelectedActors();
    if (Selected && Selected->Num()==1)
    {
        if(auto* Room=Selected->GetTop<AFactoryRoom>())
            return FText::FromString(FString::Printf(TEXT("Room    %g × %g × %g m"),Room->Size.X/100,Room->Size.Y/100,Room->Size.Z/100));
        if(auto* Proxy=Selected->GetTop<AFactoryPlaceholder>())
            return FText::FromString(FString::Printf(TEXT("%s    %g × %g × %g cm"),*Proxy->AssetId,Proxy->Size.X,Proxy->Size.Y,Proxy->Size.Z));
        if(auto* Stair=Selected->GetTop<AFactoryStair>())
            return FText::FromString(FString::Printf(TEXT("Stair    %d steps   ·   %g cm rise"),Stair->StepCount,Stair->StepCount*Stair->Rise));
        if(Selected->GetTop<AFactoryWalkway>()) return FText::FromString(TEXT("Walkway    ·    Alt-drag a path point to extend"));
    }
    return FText::FromString(TEXT("Select a room, stair, walkway or placeholder."));
}

TSharedRef<SDockTab> Spawn(const FSpawnTabArgs&)
{
    auto List=SNew(SVerticalBox);
    auto Text=[&](const TCHAR* Label,bool Heading=false){
        List->AddSlot().AutoHeight().Padding(2,Heading ? 12 : 4,2,5)
        [SNew(STextBlock).Text(FText::FromString(Label)).AutoWrapText(true)
            .Font(FCoreStyle::GetDefaultFontStyle(Heading ? "Bold" : "Regular",Heading ? 10 : 9))
            .ColorAndOpacity(Heading ? FLinearColor(.28f,.83f,.77f) : FLinearColor(.64f,.69f,.73f))];
    };
    auto Row=[&](std::initializer_list<TPair<FString,FString>> Options){
        auto Line=SNew(SHorizontalBox);
        for(const auto& Option : Options)
        {
            Line->AddSlot().FillWidth(1).Padding(2)
            [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4,6))
            .Text(FText::FromString(Option.Key))
            .IsEnabled_Lambda([](){return GEditor && !GEditor->PlayWorld;})
            .OnClicked_Lambda([Action=Option.Value](){
                if(auto* Plugin=IPythonScriptPlugin::Get();Plugin && Plugin->IsPythonInitialized())
                    Plugin->ExecPythonCommand(*FString::Printf(TEXT("import factory_builder; factory_builder.run('%s')"),*Action));
                return FReply::Handled();
            })];
        }
        List->AddSlot().AutoHeight()[Line];
    };
    Text(TEXT("ARCHITECTURE   /   01"),true);
    List->AddSlot().AutoHeight().Padding(2,2,2,10)[SNew(STextBlock).Text_Lambda(&CurrentSelection).AutoWrapText(true)];
    Row({{TEXT("New room"),TEXT("room")},{TEXT("Browse kit"),TEXT("kit")},{TEXT("Overview"),TEXT("frame")}});
    Text(TEXT("Aim at empty ground for a new room. Drag its Size diamond or enter dimensions in Details."));
    Text(TEXT("ATTACH ROOM   /   matching doors"),true);
    Row({{TEXT("North  +X"),TEXT("attach_north")},{TEXT("East  +Y"),TEXT("attach_east")}});
    Row({{TEXT("South  −X"),TEXT("attach_south")},{TEXT("West  −Y"),TEXT("attach_west")}});
    Row({{TEXT("Toggle ceiling"),TEXT("ceiling")},{TEXT("Toggle light"),TEXT("light")}});
    Text(TEXT("Tools → Factory Builder → Change wall updates matching walls. In Details, adjust offsets on both sides."));
    Text(TEXT("ACCESS"),true);
    Row({{TEXT("Add stair"),TEXT("stair")},{TEXT("Add walkway"),TEXT("walkway")}});
    Text(TEXT("Select a stair first to connect a walkway to its landing. Move path points at deck height."));
    Text(TEXT("PLACEHOLDERS"),true);
    Row({{TEXT("Box"),TEXT("box")},{TEXT("Crate"),TEXT("crate")},{TEXT("Person"),TEXT("person")}});
    Row({{TEXT("Machine"),TEXT("machine")},{TEXT("Tank"),TEXT("tank")}});
    Text(TEXT("Add design notes in Details. Select a placeholder and a mesh in the Content Browser to swap."));
    Row({{TEXT("Use mesh"),TEXT("replace")},{TEXT("Restore proxy"),TEXT("reset")}});
    Row({{TEXT("Requests"),TEXT("requests")},{TEXT("Export JSON"),TEXT("export")}});
    Text(TEXT("Play to walk   ·   F1 for test options   ·   Esc to edit"));
    UE_LOG(LogTemp,Display,TEXT("Factory Builder palette opened"));
    return SNew(SDockTab).TabRole(ETabRole::NomadTab).Label(FText::FromString(TEXT("Factory Builder")))
        [SNew(SBox).WidthOverride(320).HeightOverride(660)
        [SNew(SScrollBox)+SScrollBox::Slot().Padding(12,4,12,12)[List]]];
}
}

void RegisterFactoryBuilder()
{
    using namespace BuilderTab;
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(Name,FOnSpawnTab::CreateStatic(&Spawn))
        .SetDisplayName(FText::FromString(TEXT("Factory Builder"))).SetMenuType(ETabSpawnerMenuType::Hidden);
    Command=IConsoleManager::Get().RegisterConsoleCommand(TEXT("FactoryBuilder.Open"),TEXT("Open the Factory Builder tab"),
        FConsoleCommandDelegate::CreateLambda([](){FGlobalTabmanager::Get()->TryInvokeTab(BuilderTab::Name);}));
}
void UnregisterFactoryBuilder()
{
    if(BuilderTab::Command)
    {
        IConsoleManager::Get().UnregisterConsoleObject(BuilderTab::Command);
        if(FSlateApplication::IsInitialized())
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BuilderTab::Name);
        BuilderTab::Command=nullptr;
    }
}
#endif
