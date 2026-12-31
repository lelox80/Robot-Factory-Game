#include "FloodSense.h"
#include "FactoryGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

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
        PingSound+=T;
        ReplySound+=T;
        PCM[I]=int16(FMath::Clamp(V*Fade,-.58,.58)*32767.);
    }
    Stream->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    if (!Speaker->IsPlaying()) Speaker->Play();
}
