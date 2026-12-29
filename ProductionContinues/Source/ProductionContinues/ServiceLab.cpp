#include "ServiceLab.h"
#include "FactoryGame.h"
#include "Robot.h"
#include "TerminalFont.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

namespace
{
const FLinearColor Ink(.46f,1,.69f), Amber(1,.60f,.12f), Red(1,.18f,.06f);
const FLinearColor Back(.002f,.015f,.011f), Rule(.055f,.23f,.16f), Steel(.076f,.097f,.094f);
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

void Key(FLabCanvas& C,const FString& Title,bool Hot,bool Available)
{
    const FLinearColor Edge=Available?Ink:Amber;
    C.Rect(40,627,944,127,Hot&&Available?Ink:Available?Rule:Amber);
    C.Rect(47,634,930,113,Hot&&Available?FLinearColor(.01f,.098f,.046f):Back);
    C.Text(Title,78,692,5,Edge,848);
    if (Hot && Available) C.Text(TEXT(">"),918,692,5,Ink);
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
        Panels[I].Setup(*G,Center,Facing);
        if (I!=2)
        {
            Lab::Mesh(*G,TEXT("/Game/Kits/Terminal/SM_TerminalCase"),Center,Facing);
            auto* Hull=Lab::Box(*G,Center+FVector(0,-24,-57),{76,46,174},{},nullptr,true);
            Hull->SetActorHiddenInGame(true);
        }
        else
        {
            Plate({X,2051,107},{87,51,214},Steel,true);
            for (double S:{-1.,1.})
            {
                Plate(Center+FVector(S*36,0,0),{7,4,62},Rubber);
                Plate(Center+FVector(0,0,S*28),{77,4,6},Rubber);
                Plate(Center+FVector(S*41,2,0),{3,5,94},Ochre);
            }
            for (int K=0;K<6;++K) Plate({X,2077.,29.+K*6},{56,3,2},Rubber);
            for (double Side:{-1.,1.})
                for (int K=0;K<3;++K)
                    Plate({X+Side*41,2081,111.+K*36},{4,4,4},Steel);
            Plate({X,2078,86},{64,3,3},Rubber);
            Plate({X,2079,77},{16,5,4},Ochre);
        }
        Plate({X,2068,193},{79,25,11},Steel);
        Indicators[I]=Lab::Box(*G,{X,2082,193},{48,4,4},{},WarmLight);
        Plate({X,2050,226},{7,7,56},Rubber);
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
    Scope.Reset();
    Patch.Reset();
    Remote.Reset();
    Watch.Reset();
    DockWatch.Reset();
    Second=bReleased=false;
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
    G->Place(T.TransformPosition({-88,0,-46}),T.Rotator().Yaw);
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

void FServiceLab::DisplayCamera(FLabCanvas& C,bool Hot,bool Change)
{
    const FWatchCamera& FeedCamera=Second?DockWatch:Watch;
    C.Rect(0,0,1024,800,Back);
    C.Text(Second?TEXT("02 / DOCK"):TEXT("01 / BENCH"),38,57,6,Ink);
    C.Text(FeedCamera.Broken()?TEXT("DAMAGED"):!FeedCamera.Enabled()?TEXT("ISOLATED"):
        FeedCamera.Alarm()?TEXT("ALARM"):FeedCamera.Exposure()>0?TEXT("TRACKING"):TEXT("LIVE"),
        688,56,5,FeedCamera.Alarm()?Red:Amber,295);
    C.Rect(38,99,652,492,Rule);
    C.Rect(44,105,640,480,Back);
    if (auto* Feed=FeedCamera.Feed()) C.Image(Feed,44,105,640,480);
    else C.Text(TEXT("NO SIGNAL"),205,338,6,Amber);
    for (int J=0;J<10;++J)
        C.Rect(724,170+J*29,245,19,(10-J)<=FMath::CeilToInt(FeedCamera.Exposure()*10)?
               FeedCamera.Alarm()?Red:Amber:Rule);
    C.Text(TEXT("EXPOSURE"),720,119,4,Ink);
    C.Rect(716,467,265,121,Change?Ink:Rule);
    C.Rect(723,474,251,107,Change?FLinearColor(.01f,.098f,.046f):Back);
    C.Text(TEXT("SWITCH"),757,504,4,Ink);
    C.Text(Second?TEXT("> CAM 01"):TEXT("> CAM 02"),744,549,4,Ink);
    Key(C,FeedCamera.Broken()?TEXT("F1 / RESET SYSTEMS"):FeedCamera.Enabled()?TEXT("ISOLATE CAMERA"):TEXT("POWER ON"),Hot,!FeedCamera.Broken());
}

void FServiceLab::DisplayRemote(FLabCanvas& C,bool Hot)
{
    const bool Ready=Patch.Solved();
    C.Rect(0,0,1024,800,Back);
    C.Text(TEXT("TELEPRESENCE"),42,68,7,Ink);
    C.Text(TEXT("R04"),855,66,6,Amber);
    C.Rect(42,123,940,5,Rule);
    C.Text(TEXT("SERVICE CRAWLER"),42,188,5,Ink);
    C.Text(Remote.Restored()?TEXT("RELAY ONLINE"):Ready?TEXT("DOCK LINKED"):TEXT("NO POWER"),
        585,188,5,Ready?Ink:Amber,389);
    C.Text(Remote.Restored()?TEXT("Supply locker open."):TEXT("Drive through the low duct."),42,289,5,Ink,932);
    C.Text(Remote.Restored()?TEXT("Check the locker on the right."):TEXT("E  Reset relay to open locker."),42,348,5,Ink,932);
    C.Text(TEXT("WASD  Drive     Mouse  Look"),42,446,5,Ink,930);
    C.Text(TEXT("R  Return to your body"),42,504,5,Ink,930);
    C.Text(TEXT("Your body stays here."),42,574,5,Amber);
    Key(C,Ready?TEXT("TAKE CONTROL"):TEXT("CONNECT PATCH BAY FIRST"),Hot,Ready);
}

void FServiceLab::Tick(double Dt,bool Allow,bool Concealed,FRobot& Guard)
{
    if (!G) return;
    const bool Near=FVector::DistSquared(G->Eye,Panels[1].Glass->GetActorLocation())<850.*850.;
    const bool Local=Allow && !Remote.Active();
    const auto CCTV=Panels[0].Input(*G,Dt,Local);
    const auto Dial=Panels[1].Input(*G,Dt,Local);
    auto Wire=Panels[2].Input(*G,Dt,Local);
    const auto Robot=Panels[3].Input(*G,Dt,Local);
    auto OnKey=[](const FLabInput& I) { return I.Hover && I.Point.X>=40 && I.Point.X<=984 &&
        I.Point.Y>=627 && I.Point.Y<=754; };
    const bool Change=CCTV.Hover && CCTV.Point.X>=716 && CCTV.Point.X<=981 &&
                        CCTV.Point.Y>=467 && CCTV.Point.Y<=588;
    const bool Alarm=Watch.Alarm() || DockWatch.Alarm();
    if (Change && CCTV.Left)
    {
        Second=!Second;
        G->Sound("Relay",.32f,1.3f);
    }
    auto& ActiveCamera=Second?DockWatch:Watch;
    if (OnKey(CCTV) && CCTV.Left && !ActiveCamera.Broken())
    {
        ActiveCamera.Toggle();
        G->Sound("Relay",.50f);
    }
    const bool Monitor=Near && !Remote.Active() && G->Forward.Y<-.08;
    Watch.Update(Dt,Concealed,Monitor && !Second);
    DockWatch.Update(Dt,Concealed,Monitor && Second);
    if (!Alarm && (Watch.Alarm() || DockWatch.Alarm()))
    {
        Guard.HearImpact(G->Pawn->GetActorLocation());
        if (Near) G->Sound("Fault",.36f,1.28f);
    }
    const bool Locked=Scope.Solved(), Powered=Patch.Solved();
    Scope.Update(Dial);
    Wire.Enabled=Scope.Solved();
    Patch.Update(Wire);
    if ((!Locked && Wire.Enabled) || (!Powered && Patch.Solved())) G->Sound("Relay",.72f);
    else if (Wire.Left && Patch.Failed()) G->Sound("Fault",.45f);
    else if (Dial.Left || Dial.Right || Wire.Left || Wire.Right) G->Sound("Relay",.28f,1.35f);
    if (OnKey(Robot) && Robot.Left)
    {
        if (Patch.Solved()) Remote.Connect();
        else G->Sound("Fault",.34f);
    }
    if (Remote.Restored() && Travel<1.)
    {
        Travel=FMath::Min(1.,Travel+Dt*1.6);
        Shutter->SetActorLocation({444,2084,134.+73.*FMath::SmoothStep(0.,1.,Travel)});
    }
    SetIndicator(0,Watch.Alarm() || DockWatch.Alarm()?0:Watch.Enabled() || DockWatch.Enabled()?1:2);
    SetIndicator(1,Wire.Enabled?2:1);
    SetIndicator(2,Patch.Solved()?2:Wire.Enabled?1:0);
    SetIndicator(3,Remote.Restored()?2:Patch.Solved()?1:0);
    if (!Font.IsValid() || (Painted && (!Near || Remote.Active()))) return;
    NextPaint-=Dt;
    auto Changed=[&](int Index,const FLabInput& Input)
    {
        const bool Dirty=!Painted || Input.Left || Input.Right || Input.HoldLeft || Input.HoldRight ||
            !LastPoint[Index].Equals(Input.Point,1.);
        LastPoint[Index]=Input.Point;
        return Dirty;
    };
    if (Changed(0,CCTV) || NextPaint<=0)
    {
        Panels[0].Paint(Font.Get(),[&](FLabCanvas& C){ DisplayCamera(C,OnKey(CCTV),Change); });
        NextPaint=.1;
    }
    if (Changed(1,Dial) || Locked!=Scope.Solved())
        Panels[1].Paint(Font.Get(),[&](FLabCanvas& C){ Scope.Draw(C); });
    if (Changed(2,Wire) || Locked!=Scope.Solved() || LastFault!=Patch.Failed())
        Panels[2].Paint(Font.Get(),[&](FLabCanvas& C){ Patch.Draw(C); });
    if (Changed(3,Robot) || Powered!=Patch.Solved() || bReleased!=Remote.Restored())
        Panels[3].Paint(Font.Get(),[&](FLabCanvas& C){ DisplayRemote(C,OnKey(Robot)); });
    LastFault=Patch.Failed();
    bReleased=Remote.Restored();
    Painted=true;
}
