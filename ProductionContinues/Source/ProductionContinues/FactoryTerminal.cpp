#include "FactoryTerminal.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "TerminalFont.h"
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
        Typeface=TerminalFont::Create();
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
    const FLinearColor Ink(.42f,1.f,.64f),Muted(.22f,.70f,.44f),Amber(1,.63f,.17f);
    const FLinearColor Back(.002f,.014f,.009f),Rule(.039f,.18f,.10f);
    UKismetRenderingLibrary::ClearRenderTarget2D(this,Display,Back);
    UCanvas* Canvas=nullptr;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,Display,Canvas,Size,Context);
    if (Canvas)
    {
        auto Block=[&](double X,double Y,double W,double H,FLinearColor Color)
        {
            Canvas->K2_DrawTexture(nullptr,{X,Y},{W,H},{0,0},{1,1},Color,BLEND_Translucent);
        };
        auto Text=[&](const FString& Label,double X,double Y,double Dot,FLinearColor Color,double Span)
        {
            if (Label.IsEmpty()) return;
            const double W=FMath::Min(Dot, Span/(Label.Len()*6.-1.));
            const double H=Dot;
            for (TCHAR C : Label)
            {
                const int I=(C>=32 && C<=126?C:'?')-32;
                const FVector2D UV(double(I%16)/16.,double(I/16)/8.);
                if (I!=0)
                    Canvas->K2_DrawTexture(Typeface,{FMath::RoundToDouble(X),Y-3.5*H},{5*W,7*H},UV,
                        {5./TerminalFont::Width,7./TerminalFont::Height},Color,BLEND_Translucent);
                X+=6*W;
            }
        };
        Block(Edge,32,18,31,Muted);
        Block(Edge+24,32,8,31,Muted);
        Text(Program->Header,88,48,4,Muted,615);
        if (const auto* State=Fields.Find("state"))
        {
            Block(818,38,19,19,Amber);
            Text(*State,860,48,4,Amber,126);
        }
        Block(Edge,82,Width-2*Edge,4,Rule);
        Text(Format(P->Heading),Edge,139,7,Ink,948);
        TArray<FString> Lines;
        Format(P->Body).ParseIntoArrayLines(Lines);
        for (int I=0;I<FMath::Min(Lines.Num(),3);++I)
            Text(Lines[I],Edge,211.+I*51.,5,Ink,946);
        const int Offset=P->Recording.IsNull()?0:2;
        if (Offset)
        {
            const int Lit=HasClip()?FMath::FloorToInt(48*Cursor/Speaker->Sound->GetDuration()):0;
            for (int I=0; I<48; ++I) Block(Edge+20*I,351,13,10,I<Lit?Amber:Rule);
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
                Block(Edge,Y-HalfRow,Width-2*Edge,HalfRow*2,
                      Machine?FLinearColor(.10f,.034f,.003f):FLinearColor(.004f,.070f,.035f));
                Block(Edge,Y-HalfRow,Width-2*Edge,5,Color);
                Block(Edge,Y+HalfRow-5,Width-2*Edge,5,Color);
                Block(Edge,Y-HalfRow,12,HalfRow*2,Color);
                Block(Width-Edge-12,Y-HalfRow,12,HalfRow*2,Color);
                Text(TEXT(">"),Edge+24,Y,5,Color,29);
            }
            else
            {
                Block(Edge,Y-HalfRow,Width-2*Edge,3,Machine?Amber:Rule);
                Block(Edge,Y-HalfRow,7,HalfRow*2,Machine?Amber:Rule);
            }
            FString Label;
            if (Choice) Label=Format(Choice->Label);
            else if (!HasClip()) Label=Row==0?TEXT("TRANSCRIPT ONLY"):TEXT("AUDIO UNAVAILABLE");
            else if (Row==1) Label=TEXT("RESTART");
            else Label=Playing()?TEXT("PAUSE"):Transport==ETransport::Paused?TEXT("RESUME"):
                Transport==ETransport::Ended?TEXT("REPLAY"):TEXT("PLAY");
            Text(Label,Edge+62,Y,5,Fore,Media && Row==0?570:780);
            if (Media && Row==0 && HasClip())
            {
                const int Total=FMath::CeilToInt(Speaker->Sound->GetDuration());
                const int At=Transport==ETransport::Ended?Total:int(Cursor);
                Text(FString::Printf(TEXT("%d:%02d / %d:%02d"),At/60,At%60,Total/60,Total%60),656,Y,4,Fore,308);
            }
            else if (Choice && !Choice->Destination.IsNone())
                Text(Choice->Label.StartsWith(TEXT("BACK"))?TEXT("<"):TEXT(">"),924,Y,5,Fore,46);
        }
        // Stationary phosphor gaps are part of the glass, independent of the scene filter.
        for (int Y=0; Y<Height; Y+=6)
            Block(0,Y,Width,1,FLinearColor(0,0,0,.26f));
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
}
