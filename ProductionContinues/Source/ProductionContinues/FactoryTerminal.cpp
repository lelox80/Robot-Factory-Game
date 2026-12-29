#include "FactoryTerminal.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int Width=1024, Height=800;
constexpr double GlassTexelsPerCm=16.;
constexpr double RowY(int I) { return 438.+140.*I; }
constexpr double Edge=36., HalfRow=59.;
}

AFactoryTerminal::AFactoryTerminal()
{
    PrimaryActorTick.bCanEverTick=false;
    Screen=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
    SetRootComponent(Screen);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Glass(TEXT("/Game/Hall/SM_Glass.SM_Glass"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Base(TEXT("/Game/Hall/M_DebugPanel.M_DebugPanel"));
    Screen->SetStaticMesh(Glass.Object);
    Screen->SetMaterial(0,Base.Object);
    Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Screen->SetCastShadow(false);
    Cabinet=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Housing"));
    Cabinet->SetupAttachment(Screen);
    Cabinet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("CabinetCollision"));
    Hull->SetupAttachment(Screen);
    Hull->InitBoxExtent({24,38,88});
    Hull->SetRelativeLocation({24.25,0,-57});
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Speaker=CreateDefaultSubobject<UAudioComponent>(TEXT("Speaker"));
    Speaker->SetupAttachment(Screen);
    Speaker->bAutoActivate=false;
    Speaker->bOverrideAttenuation=true;
    Speaker->AttenuationOverrides.bSpatialize=true;
    Speaker->AttenuationOverrides.AttenuationShapeExtents=FVector(140,0,0);
    Speaker->AttenuationOverrides.FalloffDistance=670.f;
    Speaker->SetVolumeMultiplier(.82f);
}

void AFactoryTerminal::BeginPlay()
{
    Super::BeginPlay();
    if (!Program || Program->Pages.IsEmpty()) return;
    for (int I=0;I<Program->Pages.Num();++I)
    {
        const auto& P=Program->Pages[I];
        TArray<FString> Lines;
        P.Body.ParseIntoArrayLines(Lines);
        if (P.PageId.IsNone() || Index.Contains(P.PageId) || Lines.Num()>3 || P.Choices.Num()>(P.Recording.IsNull()?3:1))
        {
            UE_LOG(LogTemp,Error,TEXT("Invalid terminal page in %s at index %d"),*Program->GetName(),I);
            Index.Reset();
            return;
        }
        Index.Add(P.PageId,I);
    }
    for (const auto& P:Program->Pages)
        for (const auto& Choice:P.Choices)
            if (!Choice.Destination.IsNone() && !Index.Contains(Choice.Destination))
            {
                UE_LOG(LogTemp,Error,TEXT("Unresolved terminal destination %s"),*Choice.Destination.ToString());
                Index.Reset();
                return;
            }
    if (FApp::CanEverRender())
    {
        Typeface=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto"));
        Display=UKismetRenderingLibrary::CreateRenderTarget2D(this,Width,Height,RTF_RGBA8);
        if (auto* Material=Screen->CreateDynamicMaterialInstance(0))
            Material->SetTextureParameterValue(TEXT("Panel"),Display);
    }
    ResetSession();
}

void AFactoryTerminal::EndPlay(const EEndPlayReason::Type Reason)
{
    Stop();
    Super::EndPlay(Reason);
}

const FTerminalPage* AFactoryTerminal::Content() const
{
    return Program && Program->Pages.IsValidIndex(Page)?&Program->Pages[Page]:nullptr;
}

FName AFactoryTerminal::CurrentPage() const
{
    return Content()?Content()->PageId:NAME_None;
}

void AFactoryTerminal::SetField(FName Key,FString Value)
{
    if (const auto* Old=Fields.Find(Key); Old && *Old==Value) return;
    Fields.Add(Key,MoveTemp(Value));
    bDirty=true;
}

FString AFactoryTerminal::Format(const FString& Text) const
{
    FString Out=Text;
    for (const auto& Pair:Fields)
        Out.ReplaceInline(*(TEXT("{")+Pair.Key.ToString()+TEXT("}")),*Pair.Value);
    return Out;
}

void AFactoryTerminal::Stop()
{
    Speaker->Stop();
    Speaker->SetSound(nullptr);
    Cursor=0;
    Transport=ETransport::Idle;
}

void AFactoryTerminal::Open(int32 Next)
{
    Stop();
    Page=Next;
    Hot=INDEX_NONE;
    bDirty=true;
    if (const auto* P=Content(); P && !P->Recording.IsNull())
    {
        // A missing local recording leaves a readable transcript and a working Back button.
        if (FPackageName::DoesPackageExist(P->Recording.ToSoftObjectPath().GetLongPackageName()))
            Speaker->SetSound(P->Recording.LoadSynchronous());
    }
}

void AFactoryTerminal::ResetSession()
{
    Fields.Reset();
    Open(Index.IsEmpty()?INDEX_NONE:0);
}

bool AFactoryTerminal::HasClip() const { return Speaker->Sound && Speaker->Sound->GetDuration()>0; }
bool AFactoryTerminal::Playing() const { return Transport==ETransport::Playing; }

void AFactoryTerminal::PlayClip(bool bRestart)
{
    if (!HasClip()) return;
    if (!bRestart && (Playing() || Transport==ETransport::Paused))
    {
        const bool bPause=Playing();
        Speaker->SetPaused(bPause);
        Transport=bPause?ETransport::Paused:ETransport::Playing;
    }
    else
    {
        Speaker->Stop();
        Speaker->SetPaused(false);
        Speaker->Play();
        Cursor=0;
        Transport=ETransport::Playing;
    }
    bDirty=true;
}

FVector AFactoryTerminal::ButtonPosition(int32 Row) const
{
    return GetActorTransform().TransformPosition({0,0,(Height*.5-RowY(Row))/GlassTexelsPerCm});
}

int32 AFactoryTerminal::Trace(FVector Eye,FVector Aim,APawn* Viewer) const
{
    const FTransform T=GetActorTransform();
    const FVector O=T.InverseTransformPosition(Eye);
    const FVector D=T.InverseTransformVector(Aim.GetSafeNormal());
    if (O.X>=0 || D.X<=KINDA_SMALL_NUMBER || -O.X/D.X>Reach) return INDEX_NONE;
    const FVector P=O-D*(O.X/D.X);
    const double X=Width*.5+P.Y*GlassTexelsPerCm, Y=Height*.5-P.Z*GlassTexelsPerCm;
    if (X<Edge || X>Width-Edge) return INDEX_NONE;
    const int Offset=Content()->Recording.IsNull()?0:2;
    for (int Row=0;Row<Offset+Content()->Choices.Num();++Row)
    {
        if (FMath::Abs(Y-RowY(Row))>HalfRow || (Row<Offset&&!HasClip())) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(FactoryTerminalAim),false,Viewer);
        Query.AddIgnoredActor(this);
        if (!GetWorld()->LineTraceTestByChannel(Eye,T.TransformPosition(P),ECC_Visibility,Query))
            return Row;
    }
    return INDEX_NONE;
}

FName AFactoryTerminal::Drive(FVector Eye,FVector Aim,APawn* Viewer,bool bCanUse,bool bClick,float Dt)
{
    bConsumed=false;
    const auto* P=Content();
    if (!P) return NAME_None;
    if (Playing())
    {
        const int Old=FMath::FloorToInt(Cursor*10.f);
        const bool Audible=GetWorld()->AllowAudioPlayback() && !FParse::Param(FCommandLine::Get(),TEXT("NoSound"));
        Cursor+=Audible?FApp::GetDeltaTime():Dt;
        if (!HasClip() || (Audible?!Speaker->IsPlaying():Cursor>=Speaker->Sound->GetDuration()))
        {
            Speaker->Stop();
            Transport=ETransport::Ended;
            Cursor=HasClip()?Speaker->Sound->GetDuration():0;
            bDirty=true;
        }
        if (HasClip()) Cursor=FMath::Min(Cursor,Speaker->Sound->GetDuration());
        bDirty|=Old!=FMath::FloorToInt(Cursor*10.f);
    }
    const int Row=bCanUse?Trace(Eye,Aim,Viewer):INDEX_NONE;
    if (Hot!=Row) { Hot=Row; bDirty=true; }
    FName Command=NAME_None;
    if (bClick && Row!=INDEX_NONE)
    {
        bConsumed=true;
        const int Offset=P->Recording.IsNull()?0:2;
        if (Row<Offset) PlayClip(Row==1);
        else
        {
            const FTerminalChoice Choice=P->Choices[Row-Offset];
            if (!Choice.Destination.IsNone()) Open(Index.FindChecked(Choice.Destination));
            Command=Choice.Command;
            if (!Command.IsNone()) OnCommand.Broadcast(Command);
        }
    }
    if (bDirty) Draw();
    return Command;
}

void AFactoryTerminal::Draw()
{
    bDirty=false;
    const auto* P=Content();
    if (!P || !Display || !Typeface) return;
    const FLinearColor Ink(.35f,1.f,.72f),Muted(.20f,.68f,.50f),Amber(1,.62f,.17f);
    const FLinearColor Back(.004f,.021f,.017f),Rule(.047f,.19f,.14f);
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Display,Back);
    UCanvas* Canvas=nullptr;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Display,Canvas,Size,Context);
    if (Canvas)
    {
        auto Text=[&](FString Label,double X,double Y,double FontSize,FLinearColor Color,double Span)
        {
            const double W=Canvas->K2_TextSize(Typeface,Label,FVector2D(1,1)).X;
            const double Factor=FMath::Min(FontSize,Span/FMath::Max(1.,W));
            Canvas->K2_DrawText(Typeface,Label,{X,Y},{Factor,Factor},Color,0,FLinearColor::Transparent,
                                FVector2D::ZeroVector,false,true);
        };
        auto Bar=[&](double X,double Y,double Length,float Thickness,FLinearColor Color)
        {
            if (Length>0) Canvas->K2_DrawLine({X,Y},{X+Length,Y},Thickness,Color);
        };
        Canvas->K2_DrawLine({Edge+4,33},{Edge+4,57},8,Ink);
        Text(Program->Header,65,45,3.0,Muted,650);
        if (const auto* State=Fields.Find("state")) Text(*State,730,45,2.95,Amber,250);
        Bar(Edge,84,Width-2*Edge,3,Rule);
        Text(Format(P->Heading),Edge,141,4.35,Ink,948);
        TArray<FString> Lines;
        Format(P->Body).ParseIntoArrayLines(Lines);
        for (int I=0;I<FMath::Min(Lines.Num(),3);++I)
            Text(Lines[I],Edge,211.+I*51.,3.55,Ink,946);
        const int Offset=P->Recording.IsNull()?0:2;
        if (Offset)
        {
            Bar(Edge,355,Width-2*Edge,8,Rule);
            if (HasClip()) Bar(Edge,355,(Width-2*Edge)*Cursor/Speaker->Sound->GetDuration(),8,Amber);
        }
        for (int Row=0;Row<Offset+P->Choices.Num();++Row)
        {
            const bool Media=Row<Offset;
            const auto* Choice=Media?nullptr:&P->Choices[Row-Offset];
            const bool Machine=Choice && !Choice->Command.IsNone();
            const FLinearColor Color=Machine?Amber:Ink;
            const double Y=RowY(Row);
            const bool Active=Row==Hot;
            const FLinearColor Fore=Media&&!HasClip()?Muted:Color;
            if (Active)
            {
                Bar(Edge+HalfRow,Y,Width-2*(Edge+HalfRow),HalfRow*2,
                    Machine?FLinearColor(.14f,.056f,.008f):FLinearColor(.009f,.102f,.070f));
                Canvas->K2_DrawLine({Edge+9,Y-HalfRow+7},{Edge+9,Y+HalfRow-7},14,Color);
            }
            Canvas->K2_DrawBox({Edge,Y-HalfRow},{Width-2*Edge,HalfRow*2},Active?6:3,Active||Machine?Color:Rule);
            FString Label;
            if (Choice) Label=Format(Choice->Label);
            else if (!HasClip()) Label=Row==0?TEXT("TRANSCRIPT ONLY"):TEXT("AUDIO UNAVAILABLE");
            else if (Row==1) Label=TEXT("RESTART");
            else Label=Playing()?TEXT("PAUSE"):Transport==ETransport::Paused?TEXT("RESUME"):
                Transport==ETransport::Ended?TEXT("REPLAY"):TEXT("PLAY");
            Text(Label,Edge+33,Y,3.55,Fore,Media && Row==0?620:831);
            if (Media && Row==0 && HasClip())
            {
                const int Total=FMath::CeilToInt(Speaker->Sound->GetDuration());
                const int At=Transport==ETransport::Ended?Total:int(Cursor);
                Text(FString::Printf(TEXT("%d:%02d / %d:%02d"),At/60,At%60,Total/60,Total%60),698,Y,2.95,Fore,248);
            }
            else if (Choice && !Choice->Destination.IsNone())
                Text(Choice->Label.StartsWith(TEXT("BACK"))?TEXT("<"):TEXT(">"),916,Y,3.8,Fore,46);
        }
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
}
