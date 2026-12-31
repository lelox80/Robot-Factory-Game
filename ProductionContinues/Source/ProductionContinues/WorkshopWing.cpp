#include "Workshop.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

void FWorkshop::BuildServiceWing()
{
    // Open just one bay in the west cladding. Keep both original actors alive for teardown.
    for (TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        const auto P=It->GetActorLocation();
        if (FMath::Abs(P.X+1560.)>1.) continue;
        const auto* C=It->GetStaticMeshComponent();
        if (!C->GetStaticMesh()) continue;
        const auto Mesh=C->GetStaticMesh()->GetFName();
        if ((Mesh=="Wall600" && FMath::Abs(P.Y-3500.)<1.) ||
            (Mesh=="Cube" && P.Equals({-1560,3200,300},1.) && C->Bounds.BoxExtent.Y>1190))
        {
            WingWalls.Add(*It);
            if (Mesh=="Cube") It->SetActorEnableCollision(false);
            else It->SetActorHiddenInGame(true);
        }
    }
    const FLinearColor Iron(.055f,.065f,.06f),Yellow(.68f,.32f,.048f),Steel(.18f,.22f,.211f);
    const TCHAR* Wall=TEXT("/Game/Kits/ServiceAccess/Wall600");
    const TCHAR* Deck=TEXT("/Game/Kits/ServiceAccess/Slab600");
    auto Solid=[&](FVector P,FVector D)
    {
        auto* A=Lab::Box(*this,P,D,{},nullptr,true);
        A->SetActorHiddenInGame(true);
        A->Tags.Add("NoTraversal");
    };
    auto Face=[&](FVector P,FVector D,FLinearColor Color){
        Lab::Tint(Lab::Box(*this,P,D,{},nullptr),Color);
    };
    auto Light=[&](FVector P,float Range,float Power,FLinearColor Tint)
    {
        auto* A=World->SpawnActor<APointLight>(P,FRotator::ZeroRotator);
        A->Tags.Add("WorkshopSystemFixture");
        auto* L=CastChecked<UPointLightComponent>(A->GetLightComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);
        L->bUseInverseSquaredFalloff=false;
        L->SetAttenuationRadius(Range);
        L->SetLightColor(Tint);
        L->SetIntensity(Power);
    };
    // A caged work light over the storage bay catches the return-side seam
    // and the bracing glove when the operator comes around the cabinet.
    Face({-248,2034,243},{69,45,6},Iron);
    Face({-248,2050,236},{66,10,10},Steel);
    Lab::Box(*this,{-248,2050,230},{57,9,4},{},TEXT("/Game/Factory/M_Filament"));
    for (double X:{-275.,-257.,-239.,-221.}) Face({X,2050,227.5},{1.6,13,1.3},Iron);
    Light({-248,2077,197},420,5.1f,{.98f,.77f,.51f});
    Solid({-1560,2695,300},{20,1390,600});
    Solid({-1560,4060,300},{20,680,600});
    Solid({-1560,3555,445},{20,330,310});
    for (double Y:{3295.,3760.})
        Lab::Mesh(*this,Wall,{-1560,Y,0},{},{1,Y<3500?.317:.134,1});
    Lab::Mesh(*this,Wall,{-1560,3555,290},{},{1,.55,.517});
    for (double Y:{3394.,3716.})
    {
        Face({-1560,Y,145},{42,20,290},Iron);
        Face({-1538,Y,145},{4,11,290},Steel);
        for (int I=0;I<5;++I) Face({-1535,Y,20.+I*18},{3,11,8},Yellow);
    }
    Face({-1560,3555,293},{52,358,16},Iron);
    Lab::Box(*this,{-1560,3555,282},{21,174,6},{},TEXT("/Game/Factory/M_Filament"));
    Light({-1520,3555,240},414,3.8f,{.99f,.64f,.35f});
    // Same construction kit, plinth and finish as the adjacent maintenance hall.
    Solid({-2440,3700,-12},{1780,1400,24});
    Solid({-2440,3700,584},{1780,1400,34});
    // Continue the service wing through the west wall to the pump works.
    Solid({-3330,3197.5,290},{20,415,580});
    Solid({-3330,4060,290},{20,710,580});
    Solid({-3330,3555,435},{20,300,290});
    Face({-3330,3197.5,290},{22,415,580},Steel);
    Face({-3330,4060,290},{22,710,580},Steel);
    Face({-3330,3555,435},{22,300,290},Iron);
    for (double Y:{3395.,3715.}) Face({-3330,Y,145},{59,21,290},Iron);
    Face({-3330,3555,293},{60,350,14},Iron);
    Lab::Box(*this,{-3330,3555,282},{43,150,6},{},TEXT("/Game/Factory/M_Filament"));
    Light({-3380,3555,218},390,4.2f,{.42f,.76f,.81f});
    Solid({-2440,2990,290},{1780,20,580});
    Solid({-2440,4410,290},{1780,20,580});
    for (double X:{-3020.,-2420.,-1820.})
    {
        const double Scale=X>-2000?.9:1.;
        const double Mid=X>-2000?-1850.:X;
        for (double Y:{2990.,4410.}) Lab::Mesh(*this,Wall,{Mid,Y,0},{0,90,0},{1,Scale,1});
        for (double Y:{3300.,3900.,4300.})
        {
            const double Height=Y>4200?1./3.:1.;
            for (double Z:{-1.,603.}) Lab::Mesh(*this,Deck,{Mid,Y,Z},{},{Scale,Height,1});
        }
        Lab::Mesh(*this,TEXT("/Game/Kits/Sandbox/RoofTruss"),{Mid,3500,544},{},{Scale,1,1});
        Lab::Mesh(*this,TEXT("/Game/Kits/ServiceAccess/Manifold600"),{Mid,3058,402},{},{Scale,1,1});
        Lab::Mesh(*this,TEXT("/Game/Kits/Sandbox/LightTray"),{Mid,3510,441},{});
        for (double Y:{3502.,3518.})
            Lab::Box(*this,{Mid,Y,432},{204,7,5},{},TEXT("/Game/Factory/M_Filament"));
        Light({Mid,3500,382},610,14.f,X<-2700?FLinearColor(.97f,.61f,.31f):FLinearColor(.42f,.72f,.81f));
    }
    for (double X:{-3230.,-2520.,-1690.})
        Lab::Mesh(*this,TEXT("/Game/Kits/ServiceAccess/Column600"),{X,3050,0},{});
    // Put the light in front of the work, including the worker's hands.
    for (double X:{-2770.,-2200.})
    {
        for (double Side:{-1.,1.})
            Face({X+Side*55,3205,118},{5,6,232},Iron);
        Face({X,3205,231},{124,9,10},Steel);
        Face({X,3262,231},{6,112,6},Iron);
        Face({X,3310,231},{118,24,7},Iron);
        Lab::Box(*this,{X,3310,226},{108,17,3},{},TEXT("/Game/Factory/M_Filament"));
        Light({X+52,3315,178},208,5.f,{.98f,.77f,.53f});
    }
    Light({-2770,3400,218},335,13.f,{.95f,.71f,.49f});
    Light({-2170,3420,210},330,8.f,{.51f,.82f,.86f});
    Light({-1880,3555,275},450,5.f,{.97f,.67f,.42f});
    Light({-2940,3560,177},390,5.f,{.45f,.68f,.86f});
}

void FWorkshop::ResetAccess()
{
    if (!Systems.Ready()) return;
    if (Robot.Drilling()) Robot.EndDoorDrill();
    Access.Reset();
    Duct.Reset();
    Memory.Reset();
    AtFixture=false;
    AccessCaption.Reset();
    AccessHint({});
}

void FWorkshop::RestoreWing()
{
    if (!Systems.Ready()) return;
    Access.Shutdown();
    if (ServiceHelp && IsValid(World) && World->GetGameViewport())
        World->GetGameViewport()->RemoveViewportWidgetContent(ServiceHelp.ToSharedRef());
    if (!IsValid(World) || World->bIsTearingDown) return;
    if (IsValid(Player) && IsValid(Pawn) && Memory.Busy()) Memory.Reset();
    for (auto Wall:WingWalls)
    {
        if (!Wall.IsValid()) continue;
        if (Wall->GetStaticMeshComponent()->GetStaticMesh()->GetFName()=="Cube") Wall->SetActorEnableCollision(true);
        else Wall->SetActorHiddenInGame(false);
    }
}

void FWorkshop::AccessHint(const FString& Text)
{
    if (Text.IsEmpty())
    {
        if (ServiceHelp) ServiceHelp->SetVisibility(EVisibility::Collapsed);
        return;
    }
    if (!FApp::CanEverRender() || !World->GetGameViewport()) return;
    if (!ServiceHelp)
    {
        ServiceHelp=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(25)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.007f,.012f,.011f,.87f)).Padding(FMargin(18,9))
                [SAssignNew(ServiceText,STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",12))
                    .ColorAndOpacity(FLinearColor(.98f,.79f,.46f))]];
        World->GetGameViewport()->AddViewportWidgetContent(ServiceHelp.ToSharedRef());
    }
    if (ServiceText->GetText().ToString()!=Text) ServiceText->SetText(FText::FromString(Text));
    ServiceHelp->SetVisibility(EVisibility::HitTestInvisible);
}
