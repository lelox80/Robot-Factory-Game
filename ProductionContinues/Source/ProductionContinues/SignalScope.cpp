#include "SignalScope.h"
#include "LabSurface.h"

namespace SignalInstrument
{
struct FDial
{
    const TCHAR *Name;
    const TCHAR *Unit;
    int Minimum, Maximum, Initial, Reference;
};

constexpr FDial Dials[] = {
    {TEXT("FREQ"), TEXT("HZ"), 1, 8, 2, 4},
    {TEXT("PHASE"), TEXT("DEG"), 0, 11, 4, 2},
    {TEXT("AMPLITUDE"), TEXT("V"), 1, 8, 3, 5},
};
constexpr int Count = UE_ARRAY_COUNT(Dials);
constexpr double DialTop = 390, DialHeight = 314, HalfWidth = 152;
constexpr double DialY = 554;

double Trace(double T, int Frequency, int Phase, int Amplitude)
{
    return 256.0 - 12.5 * Amplitude * FMath::Sin(2.0 * UE_DOUBLE_PI * (Frequency * T + Phase / 12.0));
}
}

void FSignalScope::Reset()
{
    for (int I = 0; I < SignalInstrument::Count; ++I)
        Detents[I] = SignalInstrument::Dials[I].Initial;
    Focus = INDEX_NONE;
    RepeatDirection = 0;
    RepeatAfter = 0;
}

FVector2D FSignalScope::Target(int Control) const
{
    if (Control < 0 || Control >= SignalInstrument::Count) return {-1, -1};
    return {192.0 + 320.0 * Control, SignalInstrument::DialY};
}

int FSignalScope::Value(int Control) const
{
    return Control >= 0 && Control < SignalInstrument::Count ? Detents[Control] : INDEX_NONE;
}

int FSignalScope::Goal(int Control) const
{
    return Control >= 0 && Control < SignalInstrument::Count ? SignalInstrument::Dials[Control].Reference : INDEX_NONE;
}

bool FSignalScope::Solved() const
{
    for (int I = 0; I < SignalInstrument::Count; ++I)
        if (Value(I) != Goal(I)) return false;
    return true;
}

void FSignalScope::Update(const FLabInput &Input)
{
    using namespace SignalInstrument;
    const int Previous = Focus;
    Focus = INDEX_NONE;
    if (Input.Enabled && Input.Hover && !Solved() && Input.Point.Y >= DialTop && Input.Point.Y < DialTop + DialHeight)
        for (int I = 0; I < Count; ++I)
            if (FMath::Abs(Input.Point.X - Target(I).X) < HalfWidth)
                Focus = I;

    // A held click cannot transfer to another control or resume after leaving the glass.
    if (Previous != Focus) RepeatDirection = 0;
    if (Focus == INDEX_NONE || (Input.Left && Input.Right) || (Input.HoldLeft && Input.HoldRight))
    {
        RepeatDirection = 0;
        return;
    }

    if (Input.Left || Input.Right)
    {
        RepeatDirection = Input.Left ? 1 : -1;
        RepeatAfter = .46;
    }
    else
    {
        const int Held = int(Input.HoldLeft) - int(Input.HoldRight);
        if (Held != RepeatDirection) RepeatDirection = 0;
        if (!RepeatDirection) return;
        RepeatAfter -= Input.Dt;
        if (RepeatAfter > 0) return;
        RepeatAfter = .17;
    }

    const auto &Dial = Dials[Focus];
    int &Position = Detents[Focus];
    Position = FMath::Clamp(Position + RepeatDirection, Dial.Minimum, Dial.Maximum);
    // Mechanical detent at a match. A fresh click can still retune it until the whole link locks.
    if (Position == Goal(Focus)) RepeatDirection = 0;
    if (Solved()) Focus = INDEX_NONE;
}

void FSignalScope::Draw(FLabCanvas &C) const
{
    using namespace SignalInstrument;
    const FLinearColor Black(.002f,.009f,.007f), Face(.009f,.025f,.021f), Grid(.025f,.089f,.060f);
    const FLinearColor Axis(.062f,.195f,.123f), Label(.62f,.82f,.7f), Green(.14f,1.f,.46f), Gold(1.f,.54f,.08f);
    const bool Locked = Solved();
    int Matches = 0;
    for (int I = 0; I < Count; ++I) Matches += (Value(I) == Goal(I));

    C.Rect(0,0,1024,800,Black);
    C.Rect(35,28,12,43,Green);
    C.Text(TEXT("SIGNAL DIAGNOSTICS"),64,50,6,Label);
    C.Text(FString::Printf(TEXT("LOCK %d/3"),Matches),750,50,5,Locked ? Green : Gold);
    C.Rect(36,85,952,3,Axis);

    for (int I = 0; I < 3; ++I) C.Rect(50+I*18,111,12,6,Green);
    C.Text(TEXT("TARGET"),116,114,4,Green);
    C.Rect(302,111,54,6,Locked ? Green : Gold);
    C.Text(TEXT("LIVE"),372,114,4,Locked ? Green : Gold);
    C.Text(Locked ? TEXT("IN SYNC") : TEXT("MATCH WAVES"),701,114,4,Locked ? Green : Label);

    // One second across the screen. The centred grid also marks two volts per division.
    C.Rect(36,139,952,234,Face);
    for (int I = 0; I <= 20; ++I) C.Rect(51 + I*46,145,2,222,I == 10 ? Axis : Grid);
    for (int I = -4; I <= 4; ++I) C.Rect(52,255 + I*25,920,2,I == 0 ? Axis : Grid);
    for (int I = 0; I < 230; ++I)
    {
        const double A = I/230.0, B = (I+1)/230.0;
        const double X = 52.0 + I*4.0;
        C.Line(X, Trace(A,Value(0),Value(1),Value(2)), X+4, Trace(B,Value(0),Value(1),Value(2)),
               6, Locked ? Green : Gold);
        if (!Locked && I%5 < 3)
            C.Line(X, Trace(A,Goal(0),Goal(1),Goal(2)), X+4, Trace(B,Goal(0),Goal(1),Goal(2)), 6, Green);
    }

    for (int I = 0; I < Count; ++I)
    {
        const auto &Dial = Dials[I];
        const bool Active = I == Focus;
        const FLinearColor Lamp = Value(I) == Goal(I) ? Green : Gold;
        const double X = Target(I).X;
        C.Rect(X-HalfWidth,DialTop,HalfWidth*2,DialHeight,Active ? Lamp : Grid);
        C.Rect(X-HalfWidth+5,DialTop+5,HalfWidth*2-10,DialHeight-10,
               Active ? FLinearColor(.025f,.067f,.048f) : Face);
        const FString Name(Dial.Name);
        C.Text(Name,X-(6*Name.Len()-1)*2,422,4,Label);
        C.Rect(X-129,415,14,14,Lamp);

        auto Mark = [&](int Position, double Inner, double Outer, double Width, FLinearColor Tint)
        {
            const double T = double(Position-Dial.Minimum)/(Dial.Maximum-Dial.Minimum);
            const double Angle = (T-.5)*1.5*UE_DOUBLE_PI;
            const double VX = FMath::Sin(Angle), VY = -FMath::Cos(Angle);
            C.Line(X+Inner*VX,DialY+Inner*VY,X+Outer*VX,DialY+Outer*VY,Width,Tint);
        };
        for (int P = Dial.Minimum; P <= Dial.Maximum; ++P)
            Mark(P,84,101,P == Value(I) ? 8 : 4,P == Value(I) ? Lamp : Label);
        C.Disc(X,DialY+6,76,Black);
        C.Disc(X,DialY,74,Active ? Lamp : Axis);
        C.Disc(X,DialY,68,Black);
        C.Disc(X,DialY,60,FLinearColor(.043f,.064f,.056f));
        Mark(Value(I),25,68,12,Lamp);
        C.Disc(X,DialY,12,Black);
        const FString Reading = FString::Printf(TEXT("%d %s"),Value(I)*(I == 1 ? 30 : 1),Dial.Unit);
        C.Text(Reading,X-(6*Reading.Len()-1)*2.5,667,5,Lamp);
    }
    C.Rect(36,719,952,3,Axis);
    const FString Help = Locked ? TEXT("LINK READY  >  PATCH BAY") : TEXT("AIM AT DIAL   LMB +   RMB -");
    C.Text(Help,512-(6*Help.Len()-1)*2.5,755,5,Locked ? Green : Label);
}
