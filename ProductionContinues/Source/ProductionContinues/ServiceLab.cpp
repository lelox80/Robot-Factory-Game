#include "ServiceLab.h"
#include "FactoryGame.h"
#include "Robot.h"
#include "Camera/CameraActor.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/GameViewportClient.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "TerminalFont.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

namespace
{
const FLinearColor Steel(.076f,.097f,.094f);
const FLinearColor Rubber(.016f,.020f,.017f);
const TCHAR* GreenLight=TEXT("/Game/Factory/M_Status");
const TCHAR* RedLight=TEXT("/Game/Factory/M_Stop");
const TCHAR* WarmLight=TEXT("/Game/Factory/M_Filament");
}

// The pivot is on the floor, directly under the face of the instrument.
// All hardware, visibility and collision follow its local frame.
void FServiceLab::Install(FFactoryGame& Game,int I,const FTransform& Mount)
{
    check(I>=0 && I<4 && !Panels[I].Glass);
    G=&Game;
    if (FApp::CanEverRender() && !Font.IsValid()) Font.Reset(TerminalFont::Create());
    const FRotator Facing(0,Mount.Rotator().Yaw,0);
    auto At=[&](FVector Point){ return Mount.GetLocation()+Facing.RotateVector(Point); };
    const FVector Center=At({0,0,145});
    if (I==0 || I==3)
    {
        Video[I/3].Setup(*G,Panels[I],Center,Facing,I==3);
        if (I==3) Lab::Mesh(*G,TEXT("/Game/Kits/Terminal/SM_TerminalCase"),Center,Facing);
        const double Height=I==0?179.:174.;
        auto* Hull=Lab::Box(*G,At({24,0,1.+Height*.5}),{46,76,Height},Facing,nullptr,true);
        Hull->SetActorHiddenInGame(true);
    }
    else
    {
        if (I==1) Scope.Setup(*G,Panels[I],Center,Facing);
        else Patch.Setup(*G,Panels[I],Center,Facing);
        const double Height=I==1?107.:98., Top=I==1?180.:195.;
        auto* Hull=Lab::Box(*G,At({25,0,Top*.5}),{49,91,Top},Facing,nullptr,true);
        Hull->SetActorHiddenInGame(true);
        FLabParts Base;
        Base.Init(*G,At({0,0,Height}),Facing);
        const FLinearColor Paint(.113f,.124f,.094f), Zinc(.267f,.26f,.205f);
        Base.Box({23,0,-2.5},{63,101,5},Rubber);
        Base.Box({23,0,-1.3},{64,102,2.4},Zinc);
        Base.Box({25,0,-Height*.5},{45,90,Height-9},Steel);
        Base.Box({25,0,6-Height},{42,82,12},Rubber);
        Base.Box({1,0,-19},{4,85,23},Paint);
        Base.Box({-2.,0,-18},{2,23,6},Rubber);
        Base.Box({-3.1,0,-17},{1.4,21,2.3},Zinc);
        for (double Side:{-1.,1.})
        {
            Base.Box({1,Side*21,-58},{3.6,40.5,49},Paint);
            Base.Box({-1.,Side*3.3,-45},{2,2.8,12},Rubber);
            for (int J=0;J<3;++J)
                Base.Box({-.95,Side*21,-60-J*4.8},{.8,27,2.25},Rubber);
        }
    }
    Panels[I].Glass->Tags.Add(I==0?"Sensor.Video":I==1?"Sensor.Scope":I==2?"Sensor.Power":"Sensor.Remote");
    FLabParts Beacon;
    const double Z=(I==2?208.:I==1?194.:192.);
    Beacon.Init(*G,At({0,0,Z}),Facing);
    Beacon.Box({13,0,0},{25,44,10},Rubber);
    Beacon.Box({2,0,0},{4.5,42,8},Steel);
    Indicators[I]=Lab::Box(*G,At({-1,0,Z}),{2.6,31,3.8},Facing,WarmLight);
    for (double Side:{-1.,1.})
        Beacon.Box({-2.7,Side*8.,0},{.9,.61,6.6},Rubber);
    Beacon.Box({25,0,-18},{5,5,30},Steel);
}

void FServiceLab::Reset()
{
    if (!G) return;
    Help(nullptr);
    Scope.Reset();
    Patch.Reset();
    Remote.Reset();
    Watch.Reset();
    DockWatch.Reset();
    Second=false;
    Video[0].ReleaseKeys();
    Travel=0;
    if (Shutter) Shutter->SetActorLocation({444,2084,134});
    if (Supply) Supply->SetActorHiddenInGame(false);
    Painted=false;
    NextPaint=0;
}

void FServiceLab::Jump(int Index,bool Prepare)
{
    if (!G || Index<0 || Index>3 || !Panels[Index].Glass) return;
    Remote.Disconnect();
#if !UE_BUILD_SHIPPING
    if (Prepare && Index==2 && !Scope.Solved()) Scope.PrepareTest();
#endif
    const auto T=Panels[Index].Glass->GetActorTransform();
    const double Distance=Index==1 || Index==2?102.:88.;
    G->Place(T.TransformPositionNoScale({-Distance,0,-46}),T.Rotator().Yaw);
    G->Player->SetControlRotation({-12,T.Rotator().Yaw,0});
    G->bOpen=false;
    Painted=false;
    NextPaint=0;
}

void FServiceLab::SetIndicator(int Index,int State)
{
    if (!Indicators[Index] || LampState[Index]==State) return;
    LampState[Index]=State;
    Indicators[Index]->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(
        State==2?GreenLight:State==1?WarmLight:RedLight));
}

void FServiceLab::HideHelp()
{
    if (HelpLayer && IsValid(G->World) && G->World->GetGameViewport())
        G->World->GetGameViewport()->RemoveViewportWidgetContent(HelpLayer.ToSharedRef());
    HelpText.Reset();
    HelpLayer.Reset();
}

void FServiceLab::Help(const TCHAR* Caption)
{
    if (!Caption)
    {
        if (HelpLayer) HelpLayer->SetVisibility(EVisibility::Collapsed);
        return;
    }
    if (!FApp::CanEverRender() || !G->World->GetGameViewport()) return;
    if (!HelpLayer)
    {
        HelpLayer=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(15)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.009f,.014f,.012f,.89f)).Padding(FMargin(15,7))
                [SAssignNew(HelpText,STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",12))
                    .ColorAndOpacity(FLinearColor(.90f,.77f,.47f))]];
        G->World->GetGameViewport()->AddViewportWidgetContent(HelpLayer.ToSharedRef());
    }
    if (HelpText->GetText().ToString()!=Caption) HelpText->SetText(FText::FromString(Caption));
    HelpLayer->SetVisibility(EVisibility::HitTestInvisible);
}

void FServiceLab::Tick(double Dt,bool Allow,bool Concealed,FRobot* Guard,bool Incoming)
{
    if (!G) return;
    using EControl=FVideoInstrument::EControl;
    bool Near=false;
    for (const auto& Panel:Panels)
        if (Panel.Glass && FVector::DistSquared(G->Eye,Panel.Glass->GetActorLocation())<850.*850.) Near=true;
    const auto Watching=[&](int Unit)
    {
        const auto* Glass=Panels[Unit].Glass;
        return Near && Glass && !Remote.Active() &&
            FVector::DotProduct(Glass->GetActorForwardVector(),G->Forward)>.08 &&
            FVector::DotProduct(Glass->GetActorLocation()-G->Eye,G->Forward)>0;
    };
    const bool Local=Allow && !Remote.Active() && Near;
    const auto CCTV=Panels[0].Input(*G,Dt,Local,15,29); // The bottom of the keyboard extends below the glass.
    const auto Dial=Panels[1].Input(*G,Dt,Local,12);
    auto Wire=Panels[2].Input(*G,Dt,Local,15);
    const auto Robot=Panels[3].Input(*G,Dt,Local,9);
    const auto Switch=Video[0].Hit(CCTV);
    const auto Link=Video[1].Hit(Robot);
    Watch.Supply(Incoming);
    DockWatch.Supply(Incoming);
    const bool Alarm=Watch.Alarm() || DockWatch.Alarm();
    const bool Act=CCTV.Left || CCTV.Use;
    const bool Change=Act && (Switch==EControl::Previous || Switch==EControl::Next);
    if (Change)
    {
        // With two inputs both directions wrap to the other channel.
        Second=!Second;
        Video[0].PressChannel(Switch);
        G->Sound("Relay",.37f,1.23f);
    }
    auto& ActiveCamera=Second?DockWatch:Watch;
    if (Switch==EControl::Lever && Act && !ActiveCamera.Broken())
    {
        ActiveCamera.Toggle();
        G->Sound("Relay",.5f);
    }
    const bool Monitor=Watching(0);
    Watch.Update(Dt,Concealed,Monitor && !Second);
    DockWatch.Update(Dt,Concealed,Monitor && Second);
    if (!Alarm && (Watch.Alarm() || DockWatch.Alarm()))
    {
        if (Guard) Guard->HearImpact(G->Pawn->GetActorLocation());
        if (Near) G->Sound("Fault",.36f,1.28f);
    }
    const bool Locked=Scope.Solved(), Opening=Patch.Opening(), Closing=Patch.Closing();
    const int Plugs=Patch.Connected();
    const bool Held=Patch.Holding();
    const bool Turned=Scope.Update(Dial);
    Wire.Enabled=Panels[1].Glass?Scope.Solved():Incoming;
    if (Panels[2].Glass) Patch.Update(Wire,G->Hit(EKeys::R));
    // Only an explicit Source on a placed console can gate its power.
    const bool Powered=Incoming;
    Remote.Standby();
    if ((!Locked && Scope.Solved()) || (Plugs!=Patch.Connected() && Patch.Solved())) G->Sound("Relay",.72f);
    else if (!Closing && Patch.Closing()) G->Sound("Relay",.43f,.74f);
    else if (Closing && Patch.Closed()) G->Sound("Relay",.59f,.61f);
    else if (!Opening && Patch.Opening()) G->Sound("Relay",.60f,.62f);
    else if (Opening && Patch.Open()) G->Sound("Relay",.34f,.78f);
    else if ((Wire.Left || Wire.Use) && Patch.Failed()) G->Sound("Fault",.45f);
    else if (Turned) G->Sound("Relay",.22f,1.52f);
    else if (Held!=Patch.Holding() || Plugs!=Patch.Connected()) G->Sound("Relay",.34f,.94f);

    const bool Operate=Robot.Left || Robot.Use;
    if (Link==EControl::Lever && Operate)
    {
        if (Powered) Remote.Connect();
        if (!Remote.Active()) G->Sound("Fault",.34f);
    }
    else if (Operate && (Link==EControl::Bench || Link==EControl::Dock))
    {
        if (Remote.Select(Link==EControl::Bench)) G->Sound("Relay",.36f,1.2f);
        else G->Sound("Fault",.34f);
    }
    if (!Powered && Remote.Active()) Remote.Disconnect();
    const TCHAR* Hint=nullptr;
    if (Switch==EControl::Previous) Hint=TEXT("[E]  Previous camera");
    if (Switch==EControl::Next) Hint=TEXT("[E]  Next camera");
    if (Switch==EControl::Lever) Hint=ActiveCamera.Broken()?TEXT("Lens damaged"):
        ActiveCamera.Enabled()?TEXT("[E]  Isolate camera"):TEXT("[E]  Restore camera power");
    if (Dial.Hover && !Scope.Solved())
        Hint=Scope.Focused()!=INDEX_NONE?TEXT("Mouse wheel   /   Turn dial"):TEXT("Aim at a dial and scroll");
    if (Wire.Hover) Hint=Patch.Help(Wire);
    if (Link==EControl::Bench) Hint=Remote.HasGuard()?TEXT("[E]  Select Type A"):TEXT("Type A offline");
    if (Link==EControl::Dock) Hint=TEXT("[E]  Select R04 for the relay");
    if (Link==EControl::Lever)
        Hint=!Powered?TEXT("External supply offline"):Remote.TypeA()?
            TEXT("[E]  Take control of Type A"):TEXT("[E]  Take control of R04");
    Help(Remote.Active()?nullptr:Hint);
    if (Shutter && Remote.Restored() && Travel<1.)
    {
        Travel=FMath::Min(1.,Travel+Dt*1.6);
        Shutter->SetActorLocation({444,2084,134.+73.*FMath::SmoothStep(0.,1.,Travel)});
    }
    SetIndicator(0,!Incoming || Watch.Alarm() || DockWatch.Alarm()?0:Watch.Enabled() || DockWatch.Enabled()?1:2);
    SetIndicator(1,!Incoming?0:Scope.Solved()?2:1);
    SetIndicator(2,!Wire.Enabled?0:Patch.Solved()?2:1);
    SetIndicator(3,!Powered?0:Remote.Active() || Remote.Restored()?2:1);
    if (!Near && Painted) return;
    Video[0].Pose(Dt,Second,ActiveCamera.Enabled(),ActiveCamera.Broken(),ActiveCamera.Exposure());
    Video[1].Pose(Dt,!Remote.TypeA(),Remote.Active(),false,Powered?1.:0.);
    if (!Font.IsValid() || (Painted && Remote.Active())) return;
    if (Panels[1].Glass && (Turned || !Painted))
        Panels[1].Paint(Font.Get(),[&](FLabCanvas& C){ Scope.Draw(C); });
    if (Panels[2].Glass && !Painted)
        Panels[2].Paint(Font.Get(),[&](FLabCanvas& C){ Patch.Draw(C); });

    NextPaint-=Dt;
    const bool Refresh=NextPaint<=0;
    if (Panels[0].Glass && (!Painted || WasPowered!=Powered || (Refresh && Monitor) || Change || Act))
        Panels[0].Paint(Font.Get(),[&](FLabCanvas& C){ Video[0].Print(C,ActiveCamera.Feed()); });
    if (Panels[3].Glass && (!Painted || WasPowered!=Powered || Operate || (Refresh && Powered && Watching(3))))
    {
        UTexture* Picture=nullptr;
        if (Powered && Watching(3))
        {
            const auto* Camera=Remote.View();
            if (!Preview.IsValid())
                Preview=Lab::VideoFeed(G,Camera->GetActorLocation(),Camera->GetActorRotation());
            if (Preview.IsValid())
            {
                if (auto* Head=G->Bindings().FindRef("A_Head"))
                {
                    if (Remote.TypeA()) Preview->HiddenActors.AddUnique(Head);
                    else Preview->HiddenActors.Remove(Head);
                }
                Preview->SetWorldLocationAndRotation(Camera->GetActorLocation(),Camera->GetActorRotation());
                Preview->CaptureScene();
                Picture=Preview->TextureTarget.Get();
            }
        }
        Panels[3].Paint(Font.Get(),[&](FLabCanvas& C){ Video[1].Print(C,Picture); });
    }
    if (Refresh) NextPaint=.125;
    WasPowered=Powered;
    Painted=true;
}
