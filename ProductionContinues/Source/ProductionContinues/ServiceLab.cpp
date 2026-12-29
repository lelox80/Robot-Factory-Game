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
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

namespace
{
const FLinearColor Steel(.076f,.097f,.094f);
const FLinearColor Rubber(.016f,.020f,.017f), Ochre(.61f,.31f,.035f);
const TCHAR* GreenLight=TEXT("/Game/Factory/M_Status");
const TCHAR* RedLight=TEXT("/Game/Factory/M_Stop");
const TCHAR* WarmLight=TEXT("/Game/Factory/M_Filament");
void Lamp(FFactoryGame& G,FVector At,FLinearColor Color,float Radius,float Power)
{
    auto* A=G.World->SpawnActor<APointLight>(At,FRotator::ZeroRotator);
    A->Tags.Add("WorkshopSystemFixture");
    auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->bUseInverseSquaredFalloff=false;
    L->SetAttenuationRadius(Radius);
    L->SetLightColor(Color);
    L->SetIntensity(Power);
}

}

void FServiceLab::Setup(FFactoryGame& Game)
{
    G=&Game;
    if (FApp::CanEverRender()) Font.Reset(TerminalFont::Create());
    const FRotator Facing(0,-90,0);
    auto Plate=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=false)
    {
        auto* A=Lab::Box(*G,At,Size,{},nullptr,Solid);
        Lab::Tint(A,Color);
        return A;
    };
    // Service consoles face the aisle. Wiring runs behind the cabinets and into the robot dock.
    for (int I=0;I<4;++I)
    {
        const double X=-18.+116.*I;
        const FVector Center(X,2078,145);
        if (I==0 || I==3)
        {
            Video[I/3].Setup(*G,Panels[I],Center,Facing,I==3);
            Lab::Mesh(*G,TEXT("/Game/Kits/Terminal/SM_TerminalCase"),Center,Facing);
            auto* Hull=Lab::Box(*G,Center+FVector(0,-24,-57),{76,46,174},{},nullptr,true);
            Hull->SetActorHiddenInGame(true);
        }
        else
        {
            if (I==1) Scope.Setup(*G,Panels[I],Center,Facing);
            else Patch.Setup(*G,Panels[I],Center,Facing);
            const double Height=I==1?107.:98.;
            const double Top=I==1?180.:195.;
            auto* Hull=Lab::Box(*G,{X,2053,Top*.5},{91,49,Top},{},nullptr,true);
            Hull->SetActorHiddenInGame(true);
            // Riveted steel service benches. Each toe kick is inset behind the drawer.
            FLabParts Base;
            Base.Init(*G,{X,2078,Height},Facing);
            const FLinearColor Paint(.066f,.128f,.131f), Zinc(.32f,.326f,.27f);
            Base.Box({23,0,-2.5},{63,103,5},Rubber);
            Base.Box({23,0,-1.3},{64,104,2.4},Zinc);
            Base.Box({25,0,-Height*.5},{45,90,Height-9},Paint);
            Base.Box({25,0,6-Height},{42,82,12},Rubber);
            Base.Box({1,0,-19},{4,85,23},Rubber);
            Base.Box({-.6,0,-19},{1.6,83,21},Paint);
            Base.Box({-2.,0,-18},{2,23,6},Rubber);
            Base.Rod({-4,-10,-17},{-4,10,-17},1.04,Zinc);
            for (double Side:{-1.,1.})
            {
                Base.Rod({-4,Side*10,-17},{-1,Side*10,-17},1.,Zinc);
                Base.Box({1,Side*21,-58},{3.6,40.5,49},Steel);
                Base.Box({-1.,Side*3.3,-45},{1.6,3,7},Rubber);
                Base.Rod({-4,Side*3.3,-42},{-4,Side*3.3,-54},.9,Zinc);
                for (double Z:{-42.,-54.})
                    Base.Rod({-4,Side*3.3,Z},{0,Side*3.3,Z},.9,Zinc);
                for (int J=0;J<6;++J)
                    Base.Box({-.95,Side*21,-60-J*3.1},{.8,29,1.52},Rubber);
                Base.Disc({-1.6,Side*38,-19},1.15,.88,Zinc);
            }
            Base.Box({-1.6,28,-19},{.52,12,5},Zinc);
            for (int J=0;J<5;++J) Base.Box({-1.92,24.+J*1.35,-19},{.21,.68,2.9},Rubber);
        }
        FLabParts Beacon;
        const double Z=(I==2?208.:I==1?202.:192.);
        Beacon.Init(*G,{X,2078,Z},Facing);
        Beacon.Box({13,0,0},{25,50,12},Rubber);
        Beacon.Box({2,0,0},{4.5,48,10},Steel);
        Indicators[I]=Lab::Box(*G,{X,2079,Z},{35,2.6,4.7},{},WarmLight);
        for (double Side:{-1.,1.})
            Beacon.Disc({-.58,Side*21,0},1.02,1.3,{.47f,.44f,.35f});
        for (int J=-3;J<=3;++J) Beacon.Box({-2.7,J*4.85,0},{.9,.51,6.6},Rubber);
        Plate({X,2050,(255+Z)*.5},{7,7,255-Z},Rubber);
        Plate({X,2160,.6},{81,5,.9},Ochre);
    }
    for (int K=0;K<3;++K)
    {
        const double Z=239.+K*8.;
        Plate({331,2051,Z},{719,5,5},K==1?Ochre:Rubber);
        Plate({680.+K*8.,2051,Z/2},{5,5,Z},K==1?Ochre:Rubber);
    }
    // The crawler retracts a real shutter over a collectible supply. Its collision
    // follows the door so the usual reach and occlusion checks apply to the pickup.
    Plate({444,2031,102},{80,16,203},Steel,true);
    Plate({444,2059,49},{80,43,98},Steel,true);
    Plate({444,2059,185},{81,43,34},Rubber,true);
    for (double Side:{-1.,1.}) Plate({444+Side*38.,2059,133},{6,45,73},Steel,true);
    Plate({444,2060,99},{72,42,3},Ochre,true);
    Supply=Lab::Mesh(*G,TEXT("/Game/Kits/Field/FirstAid"),{444,2058,118},Facing);
    Lamp(*G,{444,2076,149},{.96f,.72f,.42f},102,2.1f);
    Shutter=Plate({444,2084,134},{73,6,70},Rubber,true);
    for (int I=0;I<7;++I)
    {
        auto* Slat=Plate({444,2088,104.+I*10.},{71,2,8},I==0?Ochre:Steel);
        Slat->AttachToActor(Shutter,FAttachmentTransformRules::KeepWorldTransform);
    }
    Plate({444,2083,64},{10,4,34},Ochre);
    Plate({444,2083,64},{34,4,10},Ochre);
    // A low feeder duct in the gap between the vault rail and the east wall.
    const double Track=688.;
    for (double S:{-1.,1.})
    {
        Plate({Track+S*60,2327,32},{9,273,64},Steel,true);
        Plate({Track+S*45,2327,.7},{6,292,1},Ochre);
        for (int I=0;I<5;++I)
        {
            const double Y=2200.+I*61.;
            Plate({Track+S*54,Y,31},{4,7,62},Rubber);
            Lab::Box(*G,{Track+S*51,Y,35},{2,9,7},{},WarmLight);
        }
    }
    Plate({Track,2327,67},{129,273,8},Steel,true);
    for (int I=0;I<9;++I) Plate({Track-56.+I*14,2189,67},{8,4,7},Ochre);
    Lamp(Game,{117,2185,259},{.77f,.93f,1},391,2.4f);
    Lamp(Game,{335,2144,214},{1,.63f,.25f},311,1.8f);
    Lamp(Game,{Track,2418,48},{1,.66f,.28f},224,3.f);
    Remote.Setup(Game,{Track,2110,14},{Track,2464,37});
    const FVector Origin(356,2100,324);
    Watch.Setup(Game,Origin,(FVector(137,2240,131)-Origin).Rotation());
    const FVector East(786,2500,303);
    DockWatch.Setup(Game,East,(FVector(472,2190,81)-East).Rotation());
    Reset();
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
    Travel=0;
    Shutter->SetActorLocation({444,2084,134});
    Supply->SetActorHiddenInGame(false);
    Painted=false;
    NextPaint=0;
}

void FServiceLab::Jump(int Index,bool Prepare)
{
    if (!G || Index<0 || Index>3) return;
    Remote.Disconnect();
#if !UE_BUILD_SHIPPING
    if (Prepare && Index>=2 && !Scope.Solved()) Scope.PrepareTest();
    if (Prepare && Index==3 && !Patch.Solved()) Patch.PrepareTest();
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
    if (LampState[Index]==State) return;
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

void FServiceLab::Tick(double Dt,bool Allow,bool Concealed,FRobot& Guard)
{
    if (!G) return;
    using EControl=FVideoInstrument::EControl;
    const bool Near=FVector::DistSquared(G->Eye,Panels[1].Glass->GetActorLocation())<850.*850.;
    const bool Local=Allow && !Remote.Active() && Near;
    const auto CCTV=Panels[0].Input(*G,Dt,Local,9);
    const auto Dial=Panels[1].Input(*G,Dt,Local,12);
    auto Wire=Panels[2].Input(*G,Dt,Local,15);
    const auto Robot=Panels[3].Input(*G,Dt,Local,9);
    const auto Switch=Video[0].Hit(CCTV);
    const auto Link=Video[1].Hit(Robot);
    const bool Alarm=Watch.Alarm() || DockWatch.Alarm();
    const bool Act=CCTV.Left || CCTV.Use;
    const bool Change=Act && (Switch==EControl::Bench || Switch==EControl::Dock);
    if (Change)
    {
        Second=Switch==EControl::Dock;
        G->Sound("Relay",.37f,1.23f);
    }
    auto& ActiveCamera=Second?DockWatch:Watch;
    if (Switch==EControl::Lever && Act && !ActiveCamera.Broken())
    {
        ActiveCamera.Toggle();
        G->Sound("Relay",.5f);
    }
    const bool Monitor=Near && !Remote.Active() && G->Forward.Y<-.08;
    Watch.Update(Dt,Concealed,Monitor && !Second);
    DockWatch.Update(Dt,Concealed,Monitor && Second);
    if (!Alarm && (Watch.Alarm() || DockWatch.Alarm()))
    {
        Guard.HearImpact(G->Pawn->GetActorLocation());
        if (Near) G->Sound("Fault",.36f,1.28f);
    }
    const bool Locked=Scope.Solved(), Powered=Patch.Solved(), Opening=Patch.Opening();
    const int Plugs=Patch.Connected();
    const bool Held=Patch.Holding();
    const bool Turned=Scope.Update(Dial);
    Wire.Enabled=Scope.Solved();
    Patch.Update(Wire);
    if ((!Locked && Wire.Enabled) || (!Powered && Patch.Solved())) G->Sound("Relay",.72f);
    else if (!Opening && Patch.Opening()) G->Sound("Relay",.60f,.62f);
    else if (Opening && Patch.Open()) G->Sound("Relay",.34f,.78f);
    else if ((Wire.Left || Wire.Use) && Patch.Failed()) G->Sound("Fault",.45f);
    else if (Turned) G->Sound("Relay",.22f,1.52f);
    else if (Held!=Patch.Holding() || Plugs!=Patch.Connected()) G->Sound("Relay",.34f,.94f);

    if (Link==EControl::Lever && (Robot.Left || Robot.Use))
    {
        if (Patch.Solved()) Remote.Connect();
        else G->Sound("Fault",.34f);
    }
    const TCHAR* Hint=nullptr;
    if (Switch==EControl::Bench || Switch==EControl::Dock) Hint=TEXT("[E]  Select camera");
    if (Switch==EControl::Lever) Hint=ActiveCamera.Broken()?TEXT("Lens damaged"):
        ActiveCamera.Enabled()?TEXT("[E]  Isolate camera"):TEXT("[E]  Restore camera power");
    if (Dial.Hover && !Scope.Solved())
        Hint=Scope.Focused()!=INDEX_NONE?TEXT("Mouse wheel   /   Turn dial"):TEXT("Aim at a dial and scroll");
    if (Wire.Hover && !Patch.Opening() && !Patch.Solved())
        Hint=!Wire.Enabled?TEXT("Match the two traces on the oscilloscope"):!Patch.Open()?TEXT("[E]  Open cabinet"):
            Patch.Holding()?TEXT("[E]  Insert plug      RMB  Cancel"):TEXT("[E]  Take plug      RMB  Unplug");
    if (Link==EControl::Lever)
        Hint=Patch.Solved()?TEXT("[E]  Take control of R04"):TEXT("Connect all three leads inside the cabinet");
    Help(Remote.Active()?nullptr:Hint);
    if (Remote.Restored() && Travel<1.)
    {
        Travel=FMath::Min(1.,Travel+Dt*1.6);
        Shutter->SetActorLocation({444,2084,134.+73.*FMath::SmoothStep(0.,1.,Travel)});
    }
    SetIndicator(0,Watch.Alarm() || DockWatch.Alarm()?0:Watch.Enabled() || DockWatch.Enabled()?1:2);
    SetIndicator(1,Wire.Enabled?2:1);
    SetIndicator(2,Patch.Solved()?2:Wire.Enabled?1:0);
    SetIndicator(3,Remote.Restored()?2:Patch.Solved()?1:0);
    if (!Near && Painted) return;
    Video[0].Pose(Dt,Second,ActiveCamera.Enabled(),ActiveCamera.Broken(),ActiveCamera.Exposure());
    Video[1].Pose(Dt,false,Remote.Active(),false,Patch.Solved()?1.:0.);
    if (!Font.IsValid() || (Painted && Remote.Active())) return;
    if (Turned || !Painted)
        Panels[1].Paint(Font.Get(),[&](FLabCanvas& C){ Scope.Draw(C); });
    if (!Painted)
        Panels[2].Paint(Font.Get(),[&](FLabCanvas& C){ Patch.Draw(C); });

    NextPaint-=Dt;
    const bool Refresh=Monitor && NextPaint<=0;
    if (!Painted || Refresh || Change || Act)
        Panels[0].Paint(Font.Get(),[&](FLabCanvas& C){ Video[0].Print(C,ActiveCamera.Feed()); });
    if (!Painted || Powered!=Patch.Solved() || (Refresh && Patch.Solved()))
    {
        UTexture* Picture=nullptr;
        if (Patch.Solved() && Monitor)
        {
            const auto* Camera=Remote.View();
            if (!Preview.IsValid())
                Preview=Lab::VideoFeed(G,Camera->GetActorLocation(),Camera->GetActorRotation());
            if (Preview.IsValid())
            {
                Preview->SetWorldLocationAndRotation(Camera->GetActorLocation(),Camera->GetActorRotation());
                Preview->CaptureScene();
                Picture=Preview->TextureTarget.Get();
            }
        }
        Panels[3].Paint(Font.Get(),[&](FLabCanvas& C){ Video[1].Print(C,Picture); });
    }
    if (Refresh) NextPaint=.125;
    Painted=true;
}
