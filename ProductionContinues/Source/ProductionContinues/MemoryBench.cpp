#include "MemoryBench.h"
#include "FactoryGame.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Kismet/KismetRenderingLibrary.h"

void FMemoryBench::Setup(FFactoryGame& Game)
{
    G=&Game;
    BuildUnit();
    BuildCartridge();
    BuildReader();
    Reset();
}

bool FMemoryBench::Busy() const
{
    return Stage==EStage::Pulling || Stage==EStage::Loading;
}

void FMemoryBench::Reset()
{
    if (!G) return;
    ButtonTime=0;
    Key.Move(PlayKey(),{});
    State(EStage::Installed);
    Pose(false);
}

void FMemoryBench::Jump()
{
    if (!G) return;
    G->Place({Head.X,Head.Y+87,99},-90);
    G->Player->SetControlRotation({-12,-90,0});
    G->bOpen=false;
}

void FMemoryBench::State(EStage Next)
{
    const bool WasBusy=Busy();
    Stage=Next;
    if (Busy()!=WasBusy)
    {
        G->Player->SetIgnoreMoveInput(Busy());
        G->Player->SetIgnoreLookInput(Busy());
    }
    Frame=Next==EStage::Playing ? 0 : -1;
    Phase=0;
    if (Busy())
    {
        G->Movement->StopMovementImmediately();
        InitialLook=G->View;
    }
    const bool Green=Next==EStage::Ready || Next==EStage::Playing || Next==EStage::End;
    Pilot->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(
        Green ? TEXT("/Game/Factory/M_Status") : TEXT("/Game/Factory/M_Stop")));
    Paint();
}

bool FMemoryBench::Aim(FVector Point,double HalfWidth,double HalfHeight,double Range) const
{
    if (G->Forward.Y>-.42 || G->Eye.Y<Point.Y+12) return false;
    const double Distance=(Point.Y-G->Eye.Y)/G->Forward.Y;
    if (Distance>Range) return false;
    const FVector P=G->Eye+G->Forward*Distance;
    if (FMath::Abs(P.X-Point.X)>HalfWidth || FMath::Abs(P.Z-Point.Z)>HalfHeight) return false;
    return !G->World->LineTraceTestByChannel(G->Eye,P,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(MemoryAccess),false,G->Pawn));
}

FString FMemoryBench::Tick(double Dt,bool Allow)
{
    if (!G) return {};
    if (Film.Num()<Count && (Stage!=EStage::Installed || FVector::DistSquared(G->Eye,Head)<420.*420.))
        Sample();
    if (ButtonTime>0)
    {
        ButtonTime=FMath::Max(0.,ButtonTime-Dt);
        Key.Move(PlayKey()-FVector(0,1.7*Factory::Smooth(ButtonTime,0,.14),0),{});
    }
    if (Stage==EStage::Playing)
    {
        Phase+=Dt;
        const int Next=FMath::FloorToInt(Phase*Rate);
        if (Next>=Count)
        {
            State(EStage::End);
            if (FVector::Dist(G->Eye,Reader)<310.) G->Sound("Fault",.21f,.74f);
        }
        else if (Frame!=Next)
        {
            Frame=Next;
            Paint();
        }
    }
    if (Busy())
    {
        const bool Pull=Stage==EStage::Pulling;
        const double Previous=Phase;
        Phase+=Dt;
        if (G->Hit(EKeys::R) || G->HasDied() || G->bOpen || G->Player->GetViewTarget()!=G->Pawn)
        {
            State(Pull?EStage::Installed:EStage::Held);
            Pose(Allow);
            return {};
        }
        const double Click=Pull?.66:1.04;
        if (Previous<Click && Phase>=Click) G->Sound("Relay",.62f,Pull?1.31f:.94f);
        Pose(true);
        if (Phase>=1.8)
        {
            State(Pull?EStage::Held:EStage::Ready);
            return Pull ? TEXT("Memory recovered   /   Carry it to the reader on the right") :
                          TEXT("Card seated   /   Use PLAY on the left");
        }
        return TEXT("R   Cancel");
    }
    if (Stage==EStage::Held) Pose(Allow);
    if (!Allow) return {};
    const bool Use=G->Movement->IsMovingOnGround() && (G->Hit(EKeys::E) || G->Hit(EKeys::LeftMouseButton));
    if (Aim(Head,20,19))
    {
        if (Stage!=EStage::Installed) return TEXT("Memory bay empty");
        if (Use) State(EStage::Pulling);
        return TEXT("E   Release head latch and remove memory");
    }
    if (Aim(PlayKey(),10,8))
    {
        if (Stage==EStage::Playing) return TEXT("Reading memory...");
        const bool Loaded=Stage==EStage::Ready || Stage==EStage::End;
        if (Use)
        {
            ButtonTime=.23;
            G->Sound(Loaded?"Relay":"Fault",.43f);
            if (Loaded) State(EStage::Playing);
        }
        if (!Loaded) return TEXT("Insert memory in the right slot first");
        return Stage==EStage::End ? TEXT("E   Replay memory") : TEXT("E   Play memory");
    }
    if (Aim(Slot(),11,9))
    {
        if (Stage==EStage::Installed) return TEXT("No card   /   Recover memory from the broken robot");
        if (Stage!=EStage::Held) return TEXT("Card seated");
        if (Use) State(EStage::Loading);
        return TEXT("E   Insert memory");
    }
    if (Aim(Reader,39,34,170) && Stage!=EStage::Playing)
    {
        if (Stage==EStage::Installed) return TEXT("Memory reader   /   Find the broken robot on the left");
        return Stage==EStage::Held ? TEXT("Insert card below the screen on the right") :
                                     TEXT("Use PLAY below the screen on the left");
    }
    if (Stage==EStage::Held && FVector::Dist(G->Eye,Head)<260.)
        return TEXT("Memory recovered   /   Reader to the right of the robot");
    return {};
}

void FMemoryBench::Sample()
{
    if (!FApp::CanEverRender()) return;
    if (!Lens.IsValid())
    {
        Lens=Lab::VideoFeed(G,Head,{});
        if (!Lens.IsValid()) return;
        Lens->PostProcessSettings.AutoExposureBias=5.8f;
        Lens->PostProcessSettings.ColorGamma=FVector4(1.,1.,1.,1.55);
        Lens->HideActorComponents(G->Pawn);
        for (auto* A:Wreck) Lens->HideActorComponents(A);
    }
    // A past run along the service aisle. Turn to inspect the reader, stagger,
    // lose balance and finally hit the deck. Never re-render frames on replay.
    using Factory::Smooth;
    const double T=double(Film.Num())/(Count-1);
    const double Fall=Smooth(T,.72,1.);
    const double Turn=Smooth(T,.12,.43)-Smooth(T,.53,.78);
    const double Shake=FMath::Sin(T*41.);
    const FVector Eye=Reader+FVector(226.-628.*Smooth(T,-.12,1.1),
        211.+Shake*1.6-64*Fall,26.+3.6*FMath::Cos(T*82.)-151.*Fall);
    const FRotator View(-6.-8*Turn-36*Fall+Shake*1.3,-158.+68*Turn-18*Fall,
        2*Shake+74*Fall+9.*FMath::Sin(T*96.)*Fall);
    auto* Target=Film.IsEmpty() ? Lens->TextureTarget.Get() :
        UKismetRenderingLibrary::CreateRenderTarget2D(G->World,320,240,RTF_RGBA8);
    if (!Target) return;
    Film.Emplace(Target);
    Lens->TextureTarget=Target;
    Lens->SetWorldLocationAndRotation(Eye,View);
    Lens->CaptureScene();
}

void FMemoryBench::Paint()
{
    Panel.Paint(Font.Get(),[&](FLabCanvas& C)
    {
        const FLinearColor Ink(.009f,.014f,.012f),Bone(.85f,.81f,.63f), Amber(1.f,.55f,.13f);
        C.Rect(0,0,1024,800,{.14f,.145f,.12f});
        C.Rect(150,47,724,488,Ink);
        C.Text(TEXT("OPTICAL MEMORY   /   MR-6"),244,12,3.6,Bone);
        C.Text(TEXT("PLAY"),214,577,4.2,Bone);
        C.Text(TEXT("MEMORY"),619,589,4.7,Bone);
        C.Text(TEXT("PUSH TO SEAT"),578,759,3.8,Bone);
        for (double X:{43.,903.})
            for (int I=0;I<16;++I) C.Rect(X,70.+I*28.,77.,10.,Ink);
        if (Stage==EStage::Playing && Film.IsValidIndex(Frame))
        {
            C.Image(Film[Frame].Get(),150,47,724,488);
            C.Rect(150,47,724,488,{.15f,.087f,.013f,.058f});
            for (int I=0;I<81;++I) C.Rect(150,47+6*I,724,1.4,{0,0,0,.31f});
            C.Rect(163,62,222,39,{0,0,0,.78f});
            C.Text(TEXT("A-17 / OPT"),175,82,3.4,Amber);
            C.Rect(610,62,249,39,{0,0,0,.78f});
            C.Text(FString::Printf(TEXT("00:0%d.%02d"),Frame/9,(Frame%9)*100/9),659,82,3.8,Amber);
            C.Rect(172,508,680.,5.,Ink);
            C.Rect(172,508,680.*(Frame+1)/Count,5.,Amber);
            for (double S:{-1.,1.})
            {
                C.Rect(511+S*41,292,21,3,Amber);
                C.Rect(511,292+S*41,3,21,Amber);
            }
            if (Frame>34)
                for (int I=0;I<Frame-34;++I)
                    C.Rect(150,117+(I*79+Frame*51)%371,724,2+I%6,{.63f,.41f,.14f,.45f});
            return;
        }
        const bool Ready=Stage==EStage::Ready, End=Stage==EStage::End;
        C.Text(TEXT("MR-6   /   OPTICAL RECORD"),198,116,4.,Bone);
        C.Rect(198,165,626,4,Amber);
        C.Text(Ready?TEXT("A-17   00:05"):End?TEXT("SIGNAL LOST"):TEXT("NO CARD"),198,270,7.,Amber);
        C.Text(Ready?TEXT("PRESS PLAY"):End?TEXT("PLAY TO REPEAT"):TEXT("INSERT MEMORY"),198,384,4.7,Bone);
    });
}
