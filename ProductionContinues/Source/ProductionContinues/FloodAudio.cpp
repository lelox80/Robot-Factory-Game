#include "FloodSense.h"
#include "FactoryGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

#include "WorkshopSwim.h"
#include "FloodHall.h"
#include "Misc/PackageName.h"

void FFloodSense::LoadKit()
{
    // Private recordings are optional. A checkout without them keeps the
    // generated water bed, sonar, heartbeat and the entire playable route.
    for (FName Name: {FName("Wade"),FName("Dive"),FName("Breath"),FName("Inhale"),FName("Gasp"),
                     FName("Depth"),FName("Heart"),FName("Drain"),FName("Stroke"),FName("Pull"),FName("Grip")})
    {
        const FString Path=TEXT("/Game/Kits/PumpAudio/A_")+Name.ToString();
        if (!FPackageName::DoesPackageExist(Path)) continue;
        if (auto* S=G->Asset<USoundBase>(Path))
        {
            G->Sounds.Add(FName(*(TEXT("Pool_")+Name.ToString())),S);
            ++Loaded;
        }
    }
}

UAudioComponent* FFloodSense::Cue(FName Key,float Level,float Pitch)
{
    if (!G->World->AllowAudioPlayback()) return nullptr;
    auto* Clip=G->Sounds.FindRef(Key);
    if (!Clip) return nullptr;
    auto* C=UGameplayStatics::SpawnSound2D(G->World,Clip,Level,Pitch);
    if (C)
    {
        ++Played;
        Tails.RemoveAll([](const auto& Tail){ return !Tail.IsValid() || !Tail->IsPlaying(); });
        Tails.Add(C);
    }
    return C;
}

void FFloodSense::StopKit()
{
    for (const auto& Tail:Tails) if (Tail.IsValid()) Tail->Stop();
    Tails.Reset();
    Bed.Reset();
    Breathing.Reset();
    SplashTrack.Reset();
    if (Speaker.IsValid()) Speaker->Stop();
    if (Stream.IsValid()) Stream->ResetAudio();
    Wash=Lift=Bubble=LP=Bass=0.;
}

void FFloodSense::Events(double Dt,const FWorkshopSwim& S)
{
    const bool Wet=S.Active(), Under=S.Under(), Alive=!S.Drowned();
    Impact=0.;
    if (!Wet) HitWater=false;
    if (Wet && !HitWater && G->Pawn->GetActorLocation().Z-G->Pawn->GetSimpleCollisionHalfHeight()<=FFloodHall::WaterZ)
    {
        HitWater=true;
        Impact=S.EntryIntensity();
        SplashTrack=Cue(Impact>.56?"Pool_Dive":"Pool_Wade",.30f+.57f*float(Impact),1.04f-.14f*float(Impact));
        Wash=Impact;
        NextStroke=.47;
    }

    // Only the eye crossing the waterline changes the air/underwater mix.
    NextBreath-=Dt;
    if (Under && !WasUnder)
    {
        if (Breathing.IsValid()) Breathing->FadeOut(.09f,0.f);
        if (SplashTrack.IsValid()) SplashTrack->FadeOut(.12f,0.f);
        Cue("Pool_Pull",.58f,.78f);
        Bed=Cue("Pool_Depth",.03f);
        if (Bed.IsValid()) Bed->AdjustVolume(.24f,.84f);
        Runoff=Submersion=0.;
        NextStroke=.36;
    }
    if (Under) Submersion+=Dt;
    if (!Under && WasUnder)
    {
        if (Bed.IsValid()) Bed->FadeOut(.16f,0.f);
        Bed.Reset();
        if (Alive && Wet && Submersion>.20)
        {
            // Effort contributes to breath debt, but a very short dunk
            // should not elicit a desperate gasp even on successive dives.
            LastBreath=FMath::Clamp(.62*Factory::Smooth(Submersion,.35,12.)+.38*(1.-S.Air()),0.,1.);
            Rinse=.84+LastBreath*.83;
            Runoff=1.;
            Cue("Pool_Drain",.27f+.22f*float(LastBreath),1.16f-.16f*float(LastBreath));
            if (Submersion>.48 && NextBreath<=0.)
            {
                ++Inhales;
                NextBreath=1.05;
                const FName Take=LastBreath>.72?"Pool_Gasp":LastBreath>.29?"Pool_Inhale":"Pool_Breath";
                Breathing=Cue(Take,.39f+.55f*float(LastBreath),1.02f-.06f*float(LastBreath));
            }
        }
        Submersion=0.;
    }
    if (Runoff>0.) Runoff=FMath::Max(0.,Runoff-Dt/Rinse);
    if (S.Climbing() && !WasClimbing)
    {
        ++Clutches;
        Cue("Pool_Grip",.79f);
    }
    if (WasClimbing && !S.Climbing() && !Wet) Cue("Pool_Drain",.21f,.89f);
    WasClimbing=S.Climbing();
    NextStroke-=Dt;
    if (Wet && Alive && HitWater && !S.Climbing() && S.Speed()>62. && NextStroke<=0.)
    {
        ++Strokes;
        const double Drive=Factory::Smooth(S.Speed(),60.,330.);
        NextStroke=S.Fast()?.49:.72;
        const float Speed=float(.92+.17*Drive+.046*FMath::Sin(Strokes*1.72));
        Cue(Under?"Pool_Pull":"Pool_Stroke",float((Under?.27:.22)+Drive*.20),Speed);
    }

    const double Urgency=Under?Factory::Smooth(1.-S.Air(),.55,.99):0.;
    Tunnel=FMath::FInterpConstantTo(Tunnel,Urgency*.94,Dt,Under?.77:1.55);
    Thump=FMath::Max(0.,Thump-Dt*4.8);
    if (Under && Alive && S.Air()<.47)
    {
        NextBeat-=Dt;
        if (NextBeat<=0.)
        {
            ++Beats;
            Thump=1.;
            NextBeat=.84-.40*Urgency;
            Cue("Pool_Heart",float(.25+.69*Urgency),float(.91+.21*Urgency));
        }
    }
    else NextBeat=0.;
}

// A close, low water wash, short air bubbles and the soft ceramic knock of
// the transducer. Keep the stream local to this swim, never change the mix.
void FFloodSense::Sound(double Dt,bool Under,double Effort)
{
    if (!G->World->AllowAudioPlayback() || (!Speaker.IsValid() && Dry<=0.)) return;
    if (Dry<=0.)
    {
        Speaker->Stop();
        Speaker->DestroyComponent();
        Speaker.Reset();
        Stream.Reset();
        return;
    }
    constexpr int Hz=24000;
    if (!Speaker.IsValid())
    {
        auto* Emitter=NewObject<UAudioComponent>(G->Pawn,NAME_None,RF_Transient);
        auto* Data=NewObject<USoundWaveProcedural>(Emitter);
        Data->SetSampleRate(Hz);
        Data->NumChannels=1;
        Data->Duration=INDEFINITELY_LOOPING_DURATION;
        Data->bLooping=false;
        Emitter->bAutoActivate=false;
        Emitter->bAllowSpatialization=false;
        Emitter->SetSound(Data);
        Emitter->RegisterComponent();
        Speaker=Emitter;
        Stream=Data;
        Wash=1.;
    }
    if (!Stream.IsValid()) return;
    const int Count=FMath::Clamp(2048-Stream->GetAvailableAudioByteCount()/2,0,2048);
    if (!Count) return;
    TArray<int16,TInlineAllocator<2048>> PCM;
    PCM.SetNumUninitialized(Count);
    const double Strength=FMath::Clamp(Effort/340.,0.,1.);
    const double Fade=Factory::Smooth(Dry,0.,.9);
    constexpr double T=1./Hz;
    for (int I=0;I<Count;++I)
    {
        Clock+=T;
        const double N=2.*Noise.FRand()-1.;
        LP+=.039*(N-LP);
        Bass+=.008*(LP-Bass);
        const double Stroke=.5+.5*FMath::Sin(Clock*(4.+4.5*Strength));
        const double Wind=(Under?.43:.16)+Strength*(.22+.47*Stroke);
        Lift+=(Wind-Lift)*.0007;
        double V=Lift*(.52*Bass+.19*LP)+Wash*(.31*LP+.035*N);
        Wash*=.99978;
        if (Under && Noise.FRand()<(1.6+Strength*6.)*T) Bubble=.048;
        if (Bubble>0.)
        {
            const double U=.048-Bubble;
            V+=.023*FMath::Sin(UE_DOUBLE_TWO_PI*U*(287.+U*3270.))*FMath::Sin(U*65.);
            Bubble-=T;
        }
        auto Knock=[](double Age,double Pitch){
            if (Age<0. || Age>.69) return 0.;
            return .105*FMath::Sin(UE_DOUBLE_TWO_PI*Age*(Pitch-Age*49.))*
                FMath::Exp(-Age*8.4)*Factory::Smooth(Age,0.,.014);
        };
        V+=Knock(PingSound,325.)+Knock(ReplySound,183.)+.74*Knock(ReplySound-.29,155.);
        if (Tunnel>.01 && Thump>0.)
        {
            // Give the low pulse a short, audible upper component on small speakers.
            const double Age=(1.-Thump)/4.8;
            const double Beat=Factory::Smooth(Age,0.,.017)*FMath::Exp(-Age*17.)*Thump;
            V+=Beat*Tunnel*((Loaded?.048:.17)*FMath::Sin(Age*UE_DOUBLE_TWO_PI*71.)+
                            .101*FMath::Sin(Age*UE_DOUBLE_TWO_PI*(148.-Age*180.)));
        }
        PingSound+=T;
        ReplySound+=T;
        PCM[I]=int16(FMath::Clamp(V*Fade,-.58,.58)*32767.);
    }
    Stream->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    if (!Speaker->IsPlaying()) Speaker->Play();
}
