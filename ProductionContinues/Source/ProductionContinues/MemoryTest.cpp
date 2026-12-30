#include "MemoryBench.h"
#include "FactoryGame.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FMemoryBench::Test(int Step)
{
    auto Shot=[&](const TCHAR* Name){
        if (FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("Memory-"))+Name,false,false);
    };
    auto Check=[&](bool OK,const TCHAR* Caption){ G->Expect(OK,Caption); };
    auto AimAt=[&](FVector Point){ G->Player->SetControlRotation((Point-G->Eye).Rotation()); };
    auto Press=[&](FKey Key){ G->Pressed.Add(Key); };
    auto ReaderStart=[&](){ G->Place({Reader.X,Reader.Y+81,99},-90); };
    switch (Step)
    {
        case 5:
            Check(Stage==EStage::Installed && !Busy() && Frame<0,TEXT("Memory installed, reader empty"));
            Check(Wreck.Num()==17 && !Wreck.Contains(G->Part("A_Head")),TEXT("Independent Type A chassis and head"));
            ReaderStart();
            break;
        case 10: AimAt(Reader); break;
        case 15: Shot(TEXT("CRT")); AimAt(PlayKey()); break;
        case 24:
            Check(Aim(PlayKey(),10,8),TEXT("Reader key visible from the aisle"));
            Press(EKeys::E);
            break;
        case 27:
            Check(ButtonTime>0 && Frame<0 && Stage==EStage::Installed,TEXT("Physical PLAY key refuses empty reader"));
            Check(Key.Location().Y<PlayKey().Y-1.,TEXT("Empty reader still depresses PLAY"));
            Shot(TEXT("Empty"));
            Press(EKeys::F1);
            break;
        case 31: Press(EKeys::S); break;
        case 43:
            Check(!G->bOpen && FVector::Dist(G->Eye,Head)<130,TEXT("F1 opens memory recovery station"));
            Check(Key.Location().Equals(PlayKey(),.1),TEXT("Reader key released on its own"));
            AimAt(Head);
            break;
        case 53:
            Check(Aim(Head,20,19),TEXT("Head latch accessible from front"));
            Shot(TEXT("Unit"));
            Press(EKeys::LeftMouseButton);
            break;
        case 76:
            Check(Stage==EStage::Pulling && Busy() && HandBound,TEXT("Worker reaches for head latch"));
            Check(G->Player->IsMoveInputIgnored() && G->Player->IsLookInputIgnored(),TEXT("Hands lock stance during reach"));
            Press(EKeys::R);
            break;
        case 79:
            Check(Stage==EStage::Installed && Card.GetLocation().Equals(Head,.1),TEXT("Cancel reseats head cartridge"));
            Check(!G->Player->IsMoveInputIgnored() && !G->Player->IsLookInputIgnored(),TEXT("Cancel releases operator input"));
            break;
        case 83: AimAt(Head); break;
        case 92: Press(EKeys::E); break;
        case 123:
            Check(Busy() && HandBound && Card.GetLocation().Equals(Head,.2),TEXT("Release precedes removal"));
            Shot(TEXT("Latch"));
            break;
        case 137:
            Check(Card.GetLocation().Y>Head.Y+9 && HandBound,TEXT("Card slides clear of its guide in hand"));
            Shot(TEXT("Pull"));
            break;
        case 152: Shot(TEXT("Lift")); break;
        case 183:
            Check(Stage==EStage::Held && !Busy() && HandBound,TEXT("Carry memory with free movement"));
            Check(Frame<0 && FVector::Dist(Card.GetLocation(),G->Eye)<60,TEXT("Card travels with operator, reader remains locked"));
            if (FApp::CanEverRender())
                Check(Film.Num()==Count && Film[0].Get()!=Film.Last().Get(),TEXT("Distinct stored sensor frames"));
            Shot(TEXT("Held"));
            break;
        case 190: ReaderStart(); break;
        case 201: AimAt(PlayKey()); break;
        case 207: Press(EKeys::LeftMouseButton); break;
        case 210:
            Check(Stage==EStage::Held && ButtonTime>0 && Frame<0,TEXT("Carrying alone does not permit playback"));
            AimAt(Slot());
            break;
        case 219:
            Check(Aim(Slot(),11,9),TEXT("Reader slot in reach"));
            Press(EKeys::E);
            break;
        case 249:
            Check(Stage==EStage::Loading && Frame<0,TEXT("Reader locked during insertion"));
            Press(EKeys::R);
            break;
        case 254:
            Check(Stage==EStage::Held && HandBound,TEXT("Cancel insertion returns cartridge to hand"));
            AimAt(Slot());
            break;
        case 264: Press(EKeys::LeftMouseButton); break;
        case 302:
            Check(Stage==EStage::Loading && HandBound && Card.GetLocation().Y>Slot().Y+10.,
                TEXT("Card aligned before final push"));
            Shot(TEXT("Insert"));
            break;
        case 315: Shot(TEXT("Seat")); break;
        case 356:
            Check(Stage==EStage::Ready && !Busy() && Frame<0,TEXT("No automatic playback after seating"));
            Check(Card.GetLocation().Equals(Slot()-FVector(0,2.4,0),.1),TEXT("Memory physically seated in reader"));
            AimAt(Reader+FVector(0,0,6));
            break;
        case 365: Shot(TEXT("Ready")); Press(EKeys::E); break;
        case 368:
            Check(Stage==EStage::Ready,TEXT("CRT is not the PLAY key"));
            AimAt(PlayKey());
            break;
        case 377: Press(EKeys::E); break;
        case 382:
            Check(Stage==EStage::Playing && Frame>=0,TEXT("Playback starts on the reader key"));
            Check(Key.Location().Y<PlayKey().Y-1.,TEXT("Seated memory accepts the physical key stroke"));
            Shot(TEXT("PlayKey"));
            AimAt(Reader+FVector(0,0,6));
            break;
        case 412:
            Check(Frame>4 && G->Player->GetViewTarget()==G->Pawn,TEXT("Robot memory advances without possession"));
            Shot(TEXT("Playback"));
            break;
        case 477: Shot(TEXT("Inspect")); break;
        case 483: G->Place({Reader.X-59.,Reader.Y+77.,99},-52); break;
        case 492: AimAt(Reader); break;
        case 512: Shot(TEXT("CRT-Side")); break;
        case 530: ReaderStart(); break;
        case 542: AimAt(Reader+FVector(0,0,6)); break;
        case 590:
            Check(Frame>38,TEXT("Final sensor failure recorded"));
            Shot(TEXT("Fall"));
            break;
        case 634:
            Check(Stage==EStage::End && Frame<0,TEXT("Playback stops at signal loss"));
            Shot(TEXT("End"));
            AimAt(PlayKey());
            break;
        case 643: Press(EKeys::LeftMouseButton); break;
        case 650:
            Check(Stage==EStage::Playing && Frame==1,TEXT("Replay starts from saved first frames"));
            Press(EKeys::F1);
            break;
        case 654: Press(EKeys::BackSpace); break;
        case 664:
            Check(!Busy() && Stage==EStage::Installed && Frame<0 && Card.GetLocation().Equals(Head,.1),
                TEXT("Station reset stops playback and restores the head card"));
            G->FinishTest();
            break;
    }
}
#endif
