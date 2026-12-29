#include "Workshop.h"
#include "FactoryTerminal.h"
#include "UnrealClient.h"
#include "Components/AudioComponent.h"

#if !UE_BUILD_SHIPPING
void FWorkshop::TestTerminal(int Step)
{
    auto* Desk=LineDesk.Get();
    if (!Desk)
    {
        Expect(false,TEXT("Workshop terminal placed"));
        FinishTest();
        return;
    }
    const bool Captures=FParse::Param(FCommandLine::Get(),TEXT("FactoryShots"));
    auto Shot=[&](const TCHAR* Name)
    {
        if (Captures) FScreenshotRequest::RequestScreenshot(FString(TEXT("LineDesk-"))+Name,false,false);
    };
    auto AimAt=[&](int Row)
    {
        Player->SetControlRotation((Desk->ButtonPosition(Row)-Eye).Rotation());
    };
    auto Click=[&](int Row)
    {
        Expect(Desk->Hovered()==Row,TEXT("Reticle matches terminal row"));
        Pressed.Add(EKeys::LeftMouseButton);
    };
    // Same view and transcript for the entire sweep, without advancing playback.
    if (Step>=100 && FParse::Param(FCommandLine::Get(),TEXT("TerminalLooks")))
    {
        static const TCHAR* Names[]={TEXT("PS1 Balanced 432p"),TEXT("PS1 Grit 360p"),TEXT("288p + dither"),
            TEXT("PS1 Raw 240p"),TEXT("PS2 Video 480i"),TEXT("Composite CRT"),TEXT("RGB Monitor"),
            TEXT("Off"),TEXT("15-bit dither"),TEXT("PS2 Soft 540p"),TEXT("PS1 Balanced 432p")};
        const int Look=(Step-100)/20;
        if (Look<UE_ARRAY_COUNT(Names))
        {
            if (Step%20==15)
            {
                Expect(FString(RetroFilterName())==Names[Look] && Desk->CurrentPage()=="Call" &&
                    !bOpen && Desk->Hovered()==0, TEXT("Filter cycle preserves glass interaction"));
                Expect(Desk->Screen->CustomDepthStencilValue==73 &&
                    bool(Desk->Screen->bRenderCustomDepth)==(Look!=7) &&
                    !Desk->Cabinet->bRenderCustomDepth,TEXT("Only active monitor glass writes depth"));
                Shot(*FString::Printf(TEXT("Look%02d"),Look));
            }
            if (Step%20==18 && Look<10) Pressed.Add(EKeys::PageUp);
        }
        if (Step==321) Pressed.Add(EKeys::PageDown);
        if (Step==325)
        {
            Expect(FString(RetroFilterName())==TEXT("PS2 Soft 540p"),TEXT("Previous filter from Balanced"));
            Pressed.Add(EKeys::End);
        }
        if (Step==331)
        {
            Expect(!Desk->Screen->bRenderCustomDepth && Lens==2 && !bOpen,TEXT("Live filter reset"));
            FinishTest();
        }
        return;
    }
    if (Step>=186 && FParse::Param(FCommandLine::Get(),TEXT("TerminalFullTape")))
    {
        if (Step==186) Expect(Desk->Playing(),TEXT("Full tape started"));
        if (Step>186 && !Desk->Playing())
        {
            Expect(Desk->CurrentPage()=="Tape" && Desk->Elapsed()>7.9f,TEXT("Shift recording finished"));
            FinishTest();
        }
        else if (Step>8000)
        {
            Expect(false,TEXT("Tape completion timeout"));
            FinishTest();
        }
        return;
    }
    switch (Step)
    {
    case 10:
        bPeaceful=true;
        Expect(Desk->CurrentPage()=="Home",TEXT("Home page available"));
        Pressed.Add(EKeys::F1);
        break;
    case 14: Pressed.Add(EKeys::Q); break;
    case 27:
        Expect(!bOpen && !Player->IsLookInputIgnored() && !Player->IsMoveInputIgnored() &&
            FVector::Dist(Eye,Desk->GetActorLocation())<138,TEXT("F1 terminal jump keeps first person"));
        Player->SetControlRotation((Desk->GetActorLocation()-Eye).Rotation());
        break;
    case 41: Shot(TEXT("Home")); break;
    case 43: AimAt(0); break;
    case 49: Click(0); break;
    case 58:
        Expect(Desk->CurrentPage()=="Message" && bReadMessage,TEXT("Incoming message"));
        Shot(TEXT("Message"));
        break;
    case 60: Click(0); break;
    case 65: Expect(Desk->CurrentPage()=="Rain",TEXT("First reply")); AimAt(1); break;
    case 70: Click(1); break;
    case 73: Expect(Desk->CurrentPage()=="Who",TEXT("Alternate reply")); AimAt(2); break;
    case 78: Click(2); break;
    case 81: AimAt(1); break;
    case 86: Click(1); break;
    case 88: AimAt(0); break;
    case 94: Click(0); break;
    case 100:
        Expect(Desk->CurrentPage()=="Call" && Desk->HasClip(),TEXT("Voice message and transcript"));
        Click(0);
        break;
    case 124:
        Expect(Desk->Playing() && Desk->Elapsed()>0,TEXT("Message playing"));
        if (FParse::Param(FCommandLine::Get(),TEXT("TerminalAudioTest")))
        {
            auto* Speaker=Desk->FindComponentByClass<UAudioComponent>();
            Expect(Speaker && Speaker->IsPlaying(),TEXT("Real audio component playing"));
        }
        Shot(TEXT("Audio"));
        break;
    case 129: Click(0); break;
    case 139: Expect(!Desk->Playing() && Desk->Elapsed()>0,TEXT("Pause keeps playback cursor")); Click(0); break;
    case 145: Expect(Desk->Playing(),TEXT("Message resumed")); AimAt(1); break;
    case 152: Click(1); break;
    case 154: Expect(Desk->Playing() && Desk->Elapsed()<.4,TEXT("Restart from beginning")); AimAt(2); break;
    case 159: Click(2); break;
    case 161: Expect(!Desk->Playing() && Desk->CurrentPage()=="Archive",TEXT("Back stops audio")); AimAt(1); break;
    case 166: Click(1); break;
    case 169: Expect(Desk->CurrentPage()=="Tape" && Desk->HasClip(),TEXT("Independent shift recording")); AimAt(0); break;
    case 174: Click(0); break;
    case 186: Expect(Desk->Playing(),TEXT("Tape playback")); AimAt(2); break;
    case 191: Click(2); break;
    case 196: Click(2); break;
    case 201: Click(2); break;
    case 205: Expect(Desk->CurrentPage()=="Control" && !Station.bHold && !Station.bTestRun,
        TEXT("Reading does not issue commands")); AimAt(1); break;
    case 211: Click(1); break;
    case 221: Expect(Station.bTestRun && Station.Phase=="Travel",TEXT("Test run advances real carriers")); AimAt(0); break;
    case 229: Click(0); break;
    case 236: Expect(Station.bHold,TEXT("Line hold engaged")); Shot(TEXT("Hold")); break;
    case 245:
        Player->SetControlRotation((Part("Head4")->GetActorLocation()-Eye).Rotation());
        break;
    case 250: Pressed.Add(EKeys::LeftMouseButton); break;
    case 336:
        Expect(Station.bHold && Station.Phase=="Travel",TEXT("Look-away and missed click keep belt held"));
        AimAt(0);
        break;
    case 343: Click(0); break;
    case 349: Expect(!Station.bHold,TEXT("Line resumed")); break;
    case 352: Place({-37,248,100},0); break;
    case 361: AimAt(2); break;
    case 374: Shot(TEXT("Side")); break;
    case 380: Click(2); break;
    case 386: Expect(Desk->CurrentPage()=="Home",TEXT("Angled interaction works")); break;
    case 430:
        Expect(Station.Phase=="Scan",TEXT("Carrier reaches scanner after release"));
        Place({-195,196,100},0);
        break;
    case 440: AimAt(0); break;
    case 448: Pressed.Add(EKeys::LeftMouseButton); break;
    case 451:
        Expect(Desk->Hovered()==INDEX_NONE && Desk->CurrentPage()=="Home",TEXT("Distant click rejected"));
        Pressed.Add(EKeys::F1);
        break;
    case 455: Pressed.Add(EKeys::X); break;
    case 460:
        Expect(!Station.bTestRun && !Station.bHold && Station.Phase=="Travel" && !bReadMessage &&
            !Desk->Playing() && Desk->CurrentPage()=="Home",TEXT("Line and session reset"));
        FinishTest();
        break;
    }
}
#endif
