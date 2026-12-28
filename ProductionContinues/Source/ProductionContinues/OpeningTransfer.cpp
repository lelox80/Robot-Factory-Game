#include "FactoryOpening.h"
#include "Components/AudioComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"

using namespace Factory;

namespace
{
const FName DeskScreens[]={"ShiftScreen0","ShiftScreen1","ShiftScreen2","TransferScreen0","TransferScreen1"};
}

void FFactoryOpening::InstallCircuits()
{
    const FName Circuits[]={"YardCircuit","Bridge0","Bridge1","Bridge2"};
    for (TActorIterator<AActor> It(World); It; ++It)
        for (int I=0;I<4;++I)
            if (It->ActorHasTag(Circuits[I])) LocalBuses[I].Add(*It);
    auto Series=[this](TArray<FName>& Out,const TCHAR* Prefix){
        for (int I=0; Base.Contains(Indexed(Prefix,I)); ++I) Out.Add(Indexed(Prefix,I));
    };
    Series(Barricade,TEXT("Barricade"));
    Series(FreightTrim[0],TEXT("SealL"));
    Series(FreightTrim[1],TEXT("SealR"));
    Series(FreightTrim[2],TEXT("TransferL"));
    Series(FreightTrim[3],TEXT("TransferR"));
    if (!FApp::CanEverRender()) return;
    // Small local fog volumes travel with the pressure wave. Only render during venting.
    for (int I=0;I<6;++I)
    {
        auto* Fog=NewObject<ULocalFogVolumeComponent>(Part("Vent"));
        Fog->SetMobility(EComponentMobility::Movable);
        Fog->SetVisibility(false);
        Fog->RadialFogExtinction=.72f;
        Fog->HeightFogExtinction=1.48f;
        Fog->HeightFogFalloff=1800.f;
        Fog->FogAlbedo={.71f,.82f,.91f};
        Fog->FogEmissive={.052f,.083f,.097f};
        Fog->RegisterComponent();
        Vapour.Add(Fog);
    }
    for (int I=0; I<10; ++I)
    {
        auto* Mesh=Part(Indexed(TEXT("Steam"),I))->GetStaticMeshComponent();
        if (auto* Mat=Mesh->CreateDynamicMaterialInstance(0))
            Mat->SetScalarParameterValue("Phase",I*1.73f);
    }
    for (int I=0; I<5; ++I) DrawConsole(I,0,false);
}

void FFactoryOpening::ApplyPower()
{
    const int Mask=(Powered?1:0) | ((1<<BridgeCount)-1)<<1;
    if (Mask==LastBus) return;
    LastBus=Mask;
    for (int I=0;I<4;++I)
    {
        const bool Live=(Mask & (1<<I))!=0;
        for (const auto& Ref:LocalBuses[I])
            if (auto* A=Ref.Get())
            {
                if (auto* C=A->FindComponentByClass<ULightComponent>()) C->SetVisibility(Live);
                else A->SetActorHiddenInGame(!Live);
            }
    }
}

void FFactoryOpening::RevealGate()
{
    if (Revealed) return;
    Revealed=true;
    VentTime=0;
    Sound("Relay",.62f);
    Atmosphere("Vent","Hydraulics",.62f,.73f);
}

void FFactoryOpening::ReleaseUnit()
{
    if (Transfer) return;
    Transfer=true;
    TransferTime=0;
    Checkpoint=5;
    Sound("Relay",.55f);
    Atmosphere("TransferL","Slide",.37f,.87f);
}

void FFactoryOpening::UpdateReveal(double Dt)
{
    if (VentTime>=0.)
    {
        VentTime+=Dt;
        const double T=VentTime;
        if (T>=.42 && T-Dt<.42) Atmosphere("Vent","Slide",.58f,.7f);
        Split=FMath::Clamp((T-.42)/3.35,0.,1.);
        if (T>=3.77 && T-Dt<3.77) Atmosphere("Vent","Latch",.55f,.61f);
        for (int I=0; I<Vapour.Num(); ++I)
        {
            auto* V=Vapour[I].Get();
            if (!V) continue;
            const double U=(T-.22-.37*(I/2)-.08*(I%2))/4.3;
            V->SetVisibility(U>0 && U<1);
            if (!V->IsVisible()) continue;
            const double Side=(I%2)?1.:-1.;
            const double Swell=Smooth(U,0.,.26)*(1.-Smooth(U,.64,1.));
            const double Advance=1.-FMath::Square(1.-U);
            const FVector Offset(-8-(144+13*I)*Advance,
                Side*(33.+(38.+I*9)*Advance+19.*FMath::Sin(U*6+I)),12+U*(18.+I*7));
            V->SetWorldLocation(Pos("Vent")+Offset);
            V->SetWorldScale3D(FVector(.01+.26*Swell));
            V->SetRadialFogExtinction(float(.64*Swell));
            V->SetHeightFogExtinction(float(1.68*Swell));
        }
        // Fine turbulent fronts across the low fog. Each pair starts later and expands
        // away from the seam. The nearest clouds thin out before passing the eye.
        for (int I=0; I<10 && FApp::CanEverRender(); ++I)
        {
            const FName Key=Indexed(TEXT("Steam"),I);
            const double U=(T-.21-.28*(I/2)-.08*(I%2))/3.86;
            const double Side=(I%2==0)?1.:-1.;
            const FVector Jet=Pos("Vent")+FVector(-20.-(195.-8.*I)*(1.-FMath::Square(1.-U)),
                Side*(14.+I*7.+U*(105.+I*5)+9.*FMath::Sin(U*8.+I)),3.+(72.+I*5)*FMath::Sqrt(FMath::Max(0.,U)));
            const double D=(Eye-Jet).Size();
            Hide(Key,U<=0 || U>=1 || D<35);
            if (Part(Key)->IsHidden()) continue;
            const FQuat Tilt=FRotationMatrix::MakeFromZX(Eye-Jet,FVector(0,1,0)).ToQuat();
            auto* Sprite=Part(Key);
            Sprite->SetActorLocationAndRotation(Jet,Tilt*FQuat(FVector::UpVector,.16*FMath::Sin(I*3+U*5)));
            const double Spread=.66+1.61*Smooth(U,0.,.80);
            Sprite->SetActorScale3D(FVector(Spread*1.45,Spread,1));
            const float Density=float(.325*Smooth(U,0.,.15)*(1.-Smooth(U,.34,.92))*Smooth(D,35.,106.));
            if (I==0 && T>=1.55 && T-Dt<1.55)
                UE_LOG(LogTemp,Display,TEXT("Pressure vent: %s at %s visible %d opacity %.2f"),
                       *GetNameSafe(Sprite->GetStaticMeshComponent()->GetMaterial(0)),*Jet.ToString(),
                       int(Sprite->GetStaticMeshComponent()->IsVisible()),Density);
            if (auto* Mat=Cast<UMaterialInstanceDynamic>(Sprite->GetStaticMeshComponent()->GetMaterial(0)))
                Mat->SetScalarParameterValue("Density",Density);
        }
        if (T>=5.5) VentTime=-1;
    }
    if (!Transfer || Safe) return;
    const double OldTime=TransferTime;
    TransferTime+=Dt;
    // The personnel gate strains against the seals before the drive picks up.
    // Scale only the drive clock. The alarm and pursuit stay in real seconds.
    constexpr double DriveRate=1.20;
    const double MotorTime=TransferTime*DriveRate;
    const double OldMotor=OldTime*DriveRate;
    constexpr double TakeUp=5.1;
    constexpr double Ramp=1.2;
    constexpr double Finish=2.86;
    const double Run=MotorTime-TakeUp;
    if (Run<0)
        ExitTravel=.20*MotorTime/TakeUp;
    else if (Run<Ramp)
        ExitTravel=.20+.145*FMath::Square(Run/Ramp);
    else
        ExitTravel=FMath::Min(1.,.345+.655*(Run-Ramp)/Finish);
    if (MotorTime>=3.28 && OldMotor<3.28) Atmosphere("TransferL","Hydraulics",.44f,.67f);
    if (Run>=.92 && OldMotor<TakeUp+.92) Atmosphere("TransferL","Slide",.46f,.81f);
    if (Run>=Ramp+Finish && OldMotor<TakeUp+Ramp+Finish) Atmosphere("TransferR","Latch",.31f,.8f);
    if (Awake || TransferTime<.56) return;
    Awake=true;
    if (Sounds.Contains("Wake") && !bPeaceful)
    {
        auto* Range=NewObject<USoundAttenuation>(World);
        Range->Attenuation.bSpatialize=true;
        Range->Attenuation.AttenuationShapeExtents=FVector(1750,0,0);
        Range->Attenuation.FalloffDistance=2300.f;
        Wake=UGameplayStatics::SpawnSoundAtLocation(World,Sounds["Wake"],Units[0].Position()+FVector(0,0,130),
            FRotator::ZeroRotator,1.18f,.95f,0.f,Range);
    }
    Units[0].Activate(true);
}

// Physical inspection monitors use the same local YZ aim test and 512 x 400 glass as Workshop.
// Render only on page or hover changes. The material keeps its render target alive.
void FFactoryOpening::DrawConsole(int I,int State,bool Hot)
{
    const int Page=State*2+int(Hot);
    if (DisplayLast[I]==Page || !FApp::CanEverRender()) return;
    DisplayLast[I]=Page;
    auto* Mesh=Part(DeskScreens[I])->GetStaticMeshComponent();
    auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    if (!Mat)
    {
        Mat=Mesh->CreateDynamicMaterialInstance(0,Asset<UMaterialInterface>(TEXT("/Game/Hall/M_DebugPanel")));
        if (!Mat) return;
        Mat->SetTextureParameterValue("Panel",UKismetRenderingLibrary::CreateRenderTarget2D(World,512,400));
    }
    auto* Target=Cast<UTextureRenderTarget2D>(Mat->K2_GetTextureParameterValue("Panel"));
    if (!Target) return;
    auto* Font=Asset<UFont>(TEXT("/Engine/EngineFonts/Roboto"));
    FDrawToRenderTargetContext Context;
    FVector2D Size;
    UCanvas* Canvas=nullptr;
    UKismetRenderingLibrary::ClearRenderTarget2D(World,Target,{.004f,.018f,.016f});
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(World,Target,Canvas,Size,Context);
    if (Canvas)
    {
        const FLinearColor Ink(.35f,.97f,.71f), Dim(.18f,.54f,.43f), Gold(1.f,.55f,.16f);
        const TCHAR* Header[]={TEXT("04   /   CLOCK"),TEXT("04   /   CALLS"),TEXT("04   /   DISPATCH"),
                              TEXT("07   /   TRANSFER"),TEXT("07   /   MANIFEST")};
        const TCHAR* Main[]={TEXT("NIGHT SHIFT"),TEXT("MISSED CALL"),TEXT("CONVEYOR  04"),TEXT("TRANSFER  07"),TEXT("BATCH  016")};
        const TCHAR* Detail[]={TEXT("03:24   /   END OF LOG"),TEXT("03:21   /   S4"),TEXT("BELT STOPPED"),TEXT("PERSONNEL GATE"),TEXT("ON HOLD")};
        const TCHAR* Read[]={TEXT("3 STILL ON SITE"),TEXT("S4   >   DISPATCH"),TEXT("BYPASS OPEN"),State==2?TEXT("PASSAGE CLEAR"):TEXT("GATE OPENING"),TEXT("1 UNIT ONLINE")};
        const TCHAR* Button[]={TEXT("VIEW ROSTER"),TEXT("TRACE CALL"),TEXT("OPEN BYPASS"),TEXT("OPEN GATE"),TEXT("CHECK BATCH")};
        auto Text=[&](const TCHAR* S,double Y,double Scale,FLinearColor C){
            Canvas->K2_DrawText(Font,S,{256,Y},{Scale,Scale},C,0,FLinearColor::Black,{0,0},true,true);
        };
        Text(Header[I],45,1.78,Dim);
        Canvas->K2_DrawLine({28,82},{484,82},3,Dim);
        Text(Main[I],137,2.1,Ink);
        const bool Operated=State && (I==2 || I==3);
        Text((I==4 && State && !Awake)?TEXT("ALL IN STANDBY"):State?Read[I]:Detail[I],207,1.78,State?Gold:Ink);
        const auto Colour=I==3 && State==2 ? Ink : Operated?Dim:Hot?Gold:Ink;
        Canvas->K2_DrawBox({23,252},{466,117},Hot?6:3,Colour);
        const TCHAR* Status=Operated?TEXT("UNLOCKED"):State?TEXT("BACK"):Button[I];
        if (I==3 && State) Status=State==2?TEXT("OPEN"):TEXT("MOVE TO GATE");
        Text(Status,310,2.19,Colour);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(World,Context);
}

FString FFactoryOpening::UseConsole()
{
    FString Hint;
    for (int I=0; I<5; ++I)
    {
        const FName Name=DeskScreens[I];
        bool Hot=false;
        if (Near(Name,202))
        {
            const FTransform& Frame=Base.FindChecked(Name);
            const FVector Origin=Frame.InverseTransformPosition(Eye);
            const FVector Dir=Frame.InverseTransformVector(Forward);
            if (Dir.X>.12 && Origin.X<0 && -Origin.X/Dir.X<=186)
            {
                const FVector P=Origin-Dir*(Origin.X/Dir.X);
                if (FMath::Abs(P.Y)<=32 && FMath::Abs(P.Z)<=25)
                {
                    FCollisionQueryParams Trace(NAME_None,false,Pawn);
                    Trace.AddIgnoredActor(Part(Name));
                    const FVector Edge=Eye+Forward*FMath::Max(0.,-Origin.X/Dir.X-25.);
                    if (!World->LineTraceTestByChannel(Eye,Edge,ECC_Visibility,Trace))
                    {
                        LookingAtScreen=true;
                        Hot=FMath::Abs(P.Y)<=29.125 && P.Z<=-6.5 && P.Z>=-21.125;
                        if (Hot && Hit(EKeys::LeftMouseButton))
                        {
                            if (I==3) ReleaseUnit();
                            else if (I==2)
                            {
                                if (!Open) { Open=true; Sound("Relay"); Sound("Slide",.38f); }
                            }
                            else { Viewed^=1<<I; Sound("Latch",.3f,1.4f); }
                        }
                        if (Hot && !((I==2 && Open) || (I==3 && Transfer))) Hint=TEXT("LMB   Select");

                    }
                }
            }
        }
        int State=(Viewed & (1<<I)) ? (I==4 && Awake ? 2 : 1) : 0;
        if (I==2) State=int(Open);
        if (I==3)
        {
            // Derive clearance from the two moving leaves, not from end-of-travel.
            const double Gap=FMath::Abs((Pos("TransferRStop")-Pos("TransferR")).Y-
                                        (Pos("TransferLStop")-Pos("TransferL")).Y)*Smooth(ExitTravel);
            State=Gap>=2.*Pawn->GetSimpleCollisionRadius()+5. ? 2 : int(Transfer);
        }
        DrawConsole(I,State,Hot);
    }
    return Hint;
}
