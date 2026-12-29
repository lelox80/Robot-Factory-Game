#include "SignalScope.h"
#include "FactoryGame.h"

namespace SignalInstrument
{
struct FDial
{
    const TCHAR *Name;
    int Minimum, Maximum, Initial, Reference;
};

constexpr FDial Dials[] = {
    {TEXT("FREQ  Hz"), 1, 8, 2, 4},
    {TEXT("PHASE  DEG"), 0, 11, 4, 2},
    {TEXT("AMPLITUDE V"), 1, 8, 3, 5},
};
constexpr int Count = UE_ARRAY_COUNT(Dials);
constexpr double Scale = 1.25, Cm = Scale / 16.;
constexpr double TubeX = 354, TubeY = 298;
constexpr double Division = 54; // Ten divisions per second, two volts per division.
constexpr double DialX = 860, LampX = 738;

const FLinearColor Enamel(.56f,.48f,.33f), Petrol(.047f,.113f,.112f), Rubber(.009f,.013f,.012f);
const FLinearColor Nickel(.43f,.45f,.39f), Bakelite(.031f,.039f,.037f), Ivory(.88f,.78f,.51f);
const FLinearColor Vermilion(.85f,.12f,.025f);

// Pixels to unscaled instrument space. Depth increases outwards, toward the operator.
FVector At(double X, double Y, double Depth = 0)
{
    return {-Depth, (X - 512) * Cm, (400 - Y) * Cm};
}

double Angle(const FDial &Dial, double Position)
{
    return -135. + 270. * (Position - Dial.Minimum) / (Dial.Maximum - Dial.Minimum);
}

void Case(FLabParts &P)
{
    // Folded steel skins with rounded end caps and a stepped reveal around the face.
    auto Shell = [&](double Front, double Back, double W, double H, double R, FLinearColor Color)
    {
        const double X = (Front + Back) * .5, Depth = Back - Front;
        P.Box({X,0,0}, {Depth,W-2*R,H}, Color);
        P.Box({X,0,0}, {Depth-.06,W,H-2*R}, Color);
        for (double Y : {R-W*.5,W*.5-R})
            for (double Z : {R-H*.5,H*.5-R})
                P.Disc({X,Y,Z}, R, Depth-.14, Color);
    };
    Shell(3.2,47.5,90,68,4.2,Petrol);
    Shell(1.7,4.3,91,69,4.5,Rubber);
    Shell(.25,2.4,92,70,4.8,Enamel);
    Shell(45.4,48.6,91,69,4.5,Enamel);
    for (double Side : {-1.,1.})
    {
        const double Grip = Side * 43.;
        for (double S : {-1.,1.})
        {
            P.Box({24+S*16,Side*32,-36}, {8,11,4}, Rubber);
            P.Disc({-.22,Grip,S*30.5}, 1.2, 1, Nickel);
            P.Box({-.77,Grip,S*30.5}, {.16,1.8,.24}, Rubber, {0,0,Side*28});
            const double Z = S * 22.;
            P.Disc({-.36,Grip,Z}, 2.4, 1.3, Petrol);
            P.Rod({-.6,Grip,Z}, {-6.3,Grip,Z}, 1.38, Nickel);
            P.Rod({-6,Grip,Z}, {-8.6,Grip,S*19.4}, 1.38, Nickel);
        }
        P.Rod({-8.5,Grip,-20}, {-8.5,Grip,20}, 1.32, Nickel);
        P.Rod({-8.5,Grip,-15}, {-8.5,Grip,15}, 1.64, Bakelite);
        for (int I=0; I<10; ++I)
            P.Box({13.+I*2.7,Side*45,15}, {1.15,.22,14}, Rubber);
        P.Box({23,Side*17,34.4}, {7,6,1.1}, Nickel);
        P.Rod({23,Side*17,34}, {23,Side*17,40}, 1.35, Nickel);
    }
    P.Rod({23,-18,40}, {23,18,40}, 1.65, Bakelite);
    for (int I=0; I<12; ++I)
        P.Box({9.+I*2.8,-28,34}, {1.3,14,.18}, Rubber);
}

// Straight sections meet three facets per corner. Concentric lips leave the graticule
// behind a deep charcoal light shield, with a thin exposed aluminium edge.
void Bezel(FLabParts &P)
{
    const FVector Origin = At(TubeX, TubeY);
    const double HalfW = 254*Cm, HalfH = 191*Cm;
    auto Lip = [&](double R, double Width, double Depth, FLinearColor Color)
    {
        const FVector O = Origin - FVector(Depth*.5,0,0);
        const double Mid = R*Cm, Band = Width*Cm;
        for (double S : {-1.,1.})
        {
            P.Box(O+FVector(0,0,S*(HalfH+Mid)), {Depth,2*HalfW,Band}, Color);
            P.Box(O+FVector(0,S*(HalfW+Mid),0), {Depth,Band,2*HalfH}, Color);
            for (double T : {-1.,1.})
                for (int J=0; J<3; ++J)
                {
                    const FRotator Tilt(0,0,(S<0 ? 180. : 0.) + S*T*(15.+J*30));
                    const FVector Center = O + FVector(0,T*HalfW,S*HalfH);
                    P.Box(Center + Tilt.RotateVector({0,0,Mid}),
                          {Depth-.04*(J+1),2*(Mid+Band*.5)*FMath::Tan(UE_DOUBLE_PI/12),Band}, Color,Tilt);
                }
        }
    };
    Lip(82,17,1.8,Petrol);
    Lip(72,5,2.3,Nickel);
    Lip(61,18,3.8,Bakelite);
    P.Box(At(699,400,.23), {.6,.66,62.5}, Nickel);
    P.Box(At(351,595,.25), {.61,54,.36}, Nickel);
    // Two recessed coaxial inputs. The contrasting collars repeat the trace legend.
    for (double X : {420.,595.})
    {
        const FVector Port = At(X,705);
        P.Disc(Port + FVector(-.3,0,0), 4.65,.8,Rubber);
        P.Disc(Port + FVector(-.85,0,0), 4.2,.7,X<500 ? Enamel : Petrol);
        P.Disc(Port + FVector(-1.6,0,0), 3.,2.2,Nickel);
        P.Disc(Port + FVector(-2.72,0,0), 2.2,.18,Rubber);
        P.Disc(Port + FVector(-2.82,0,0), 1.25,.25,Ivory);
        P.Disc(Port + FVector(-3,0,0), .54,.25,Bakelite);
        P.Box(Port + FVector(-2.1,0,0), {.68,7,.68}, Nickel);
    }
}

void Knob(FLabParts &Rotor)
{
    Rotor.Disc({-1.6,0,0}, 5.38,1.15,Bakelite);
    Rotor.Disc({-3.1,0,0}, 4.64,3.15,Rubber);
    for (int I=0; I<18; ++I)
    {
        const FRotator Flute(0,0,I*20.);
        Rotor.Box(Flute.RotateVector({-3.34,0,4.58}), {2.65,.82,.59}, Bakelite, Flute);
    }
    Rotor.Disc({-4.7,0,0}, 3.95,.35,Nickel);
    Rotor.Disc({-4.92,0,0}, 3.55,.4,Bakelite);
    Rotor.Box({-5.22,0,2.38}, {.38,.89,4.64}, Ivory);
    Rotor.Box({-4.9,0,4.86}, {1.15,1.02,1.07}, Vermilion);
    Rotor.Disc({-5.13,0,0}, .83,.43,Nickel);
}
}

void FSignalScope::Setup(FFactoryGame &G, FLabSurface &Panel, FVector Center, FRotator Facing)
{
    using namespace SignalInstrument;
    Panel.Setup(G, Center, Facing, Scale, true);
    Panel.Phosphor(48,55,660,541);
    Mount = FTransform(Facing, Center);
    FLabParts Housing;
    Housing.Init(G, Center, Facing);
    Case(Housing);
    Bezel(Housing);
    for (int I=0; I<Count; ++I)
    {
        const FVector Hub = At(Target(I).X, Target(I).Y);
        Housing.Disc(Hub+FVector(-.5,0,0), 5.82,1.,Nickel);
        Knobs[I].Init(G, Mount.TransformPosition(Hub), Facing);
        Knob(Knobs[I]);

        const FVector Pilot = At(LampX, Target(I).Y+108);
        Housing.Disc(Pilot+FVector(-.23,0,0), 1.28,.6,Nickel);
        Housing.Disc(Pilot+FVector(-.54,0,0), 1.04,.35,Rubber);
        Lamps[I].Init(G, Mount.TransformPosition(Pilot), Facing);
        Lamps[I].Glow({-.8,0,0}, {.42,1.36,1.36}, TEXT("/Game/Factory/M_Status"));
    }
    Reset();
}

void FSignalScope::SetDial(int Control, int Position, bool Snap)
{
    Detents[Control] = Position;
    Lamps[Control].Show(Position == Goal(Control));
    if (Snap) Turn(Control, Position);
}

void FSignalScope::Turn(int Control, double Position)
{
    using namespace SignalInstrument;
    Spindle[Control] = Position;
    const FVector2D Point = Target(Control);
    const FRotator Roll(0,0,Angle(Dials[Control],Position));
    Knobs[Control].Move(Mount.TransformPosition(At(Point.X,Point.Y)), Mount.TransformRotation(Roll.Quaternion()).Rotator());
}

void FSignalScope::Reset()
{
    for (int I = 0; I < SignalInstrument::Count; ++I)
        SetDial(I, SignalInstrument::Dials[I].Initial, true);
    Focus = INDEX_NONE;
}

#if !UE_BUILD_SHIPPING
void FSignalScope::PrepareTest()
{
    for (int I = 0; I < SignalInstrument::Count; ++I)
        SetDial(I, Goal(I), true);
    Focus = INDEX_NONE;
}
#endif

FVector2D FSignalScope::Target(int Control) const
{
    if (Control < 0 || Control >= SignalInstrument::Count) return {-1, -1};
    return {SignalInstrument::DialX, 128. + 262.*Control};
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

bool FSignalScope::Update(const FLabInput &Input)
{
    const bool Changed = ReadWheel(Input);
    // Let the pointer settle even if the operator looked away or the last detent
    // latched the interlock. Interpolate the shaft position, never past a hard stop.
    for (int I=0; I<SignalInstrument::Count; ++I)
    {
        const double Gap = Value(I)-Spindle[I];
        if (Gap == 0) continue;
        const double Speed = 14.*FMath::Max(1.,FMath::Abs(Gap));
        Turn(I,FMath::FInterpConstantTo(Spindle[I],double(Value(I)),Input.Dt,Speed));
    }
    return Changed;
}

bool FSignalScope::ReadWheel(const FLabInput &Input)
{
    using namespace SignalInstrument;
    Focus = INDEX_NONE;
    if (!Input.Enabled || !Input.Hover || Solved()) return false;
    // Test the protruding cap and the skirt. A ray aimed at the metal between
    // adjacent knobs must not turn either shaft, even when viewed obliquely.
    for (int I=0; I<Count; ++I)
    {
        if (FVector2D::DistSquared(Input.AtDepth(DialDepth()), Target(I)) <= FMath::Square(5.1/Cm) ||
            FVector2D::DistSquared(Input.AtDepth(2.1), Target(I)) <= FMath::Square(5.4/Cm))
        {
            Focus = I;
            break;
        }
    }
    if (Focus == INDEX_NONE || !Input.Wheel) return false;
    const FDial &Dial = Dials[Focus];
    const int Position = FMath::Clamp(Value(Focus) + Input.Wheel, Dial.Minimum, Dial.Maximum);
    if (Position == Value(Focus)) return false;
    SetDial(Focus, Position, false);
    if (Solved()) Focus = INDEX_NONE;
    return true;
}

void FSignalScope::Draw(FLabCanvas &C) const
{
    using namespace SignalInstrument;
    const FLinearColor Ink(.014f,.024f,.023f), Face(.098f,.154f,.151f), Paint(.95f,.89f,.69f);
    const FLinearColor Phosphor(.18f,1.f,.43f), Reference(.99f,.79f,.24f);
    const FLinearColor Grid(.032f,.13f,.073f), Axis(.072f,.25f,.155f);
    auto Legend = [&](const FString &Text, double X, double Y, double Dot, FLinearColor Color)
    {
        C.Text(Text,X-(6*Text.Len()-1)*Dot*.5,Y,Dot,Color);
    };

    // Screen-printed fascia. Only the glass inside the bezel is emissive.
    C.Rect(0,0,1024,800,Face);
    C.Rect(0,0,700,597,Ink);
    C.Rect(0,598,699,202,Enamel);
    C.Rect(16,612,312,174,Petrol);
    C.Rect(23,619,298,160,Paint);
    C.Rect(26,622,292,154,Petrol);
    for (int I=0; I<3; ++I)
        C.Line(48+I*18,686,67+I*18,642,10,Paint);
    Legend(TEXT("72-S"),208,664,8,Paint);
    Legend(TEXT("OSCILLOSCOPE"),172,714,4,Paint);
    Legend(TEXT("2 V/DIV  0.1 s/DIV"),172,755,2.5,Paint);
    Legend(TEXT("REF"),420,627,4,Ink);
    Legend(TEXT("LIVE"),595,627,4,Ink);
    for (int I=0; I<3; ++I)
        C.Rect(369+I*39,776,24,7,Ink);
    C.Rect(544,776,102,7,Ink);

    for (int I=0; I<Count; ++I)
    {
        const FDial &Dial = Dials[I];
        const double X = Target(I).X, Y = Target(I).Y;
        C.Disc(X,Y,79,Ink);
        const int Steps = (Dial.Maximum-Dial.Minimum)*4;
        for (int J=0; J<=Steps; ++J)
        {
            const double Radians = FMath::DegreesToRadians(Angle(Dial,Dial.Minimum+J*.25));
            const double U = FMath::Sin(Radians), V = -FMath::Cos(Radians);
            const bool Major = J%4==0;
            const double R = Major ? 96. : 87.;
            C.Line(X+80*U,Y+80*V,X+R*U,Y+R*V,Major?5:2,Paint);
            if (Major)
            {
                const int Reading = (Dial.Minimum+J/4)*(I==1 ? 30 : 1);
                Legend(FString::FromInt(Reading),X+111*U,Y+111*V,I==1?2.45:3.,Paint);
            }
        }
        Legend(Dial.Name,X+20,Y+108,3.6,Paint);
        if (I<Count-1) C.Rect(720,Y+131,285,2,Ink);
    }

    // Phosphor falls off near the rounded edge of the glass.
    C.Rect(43,50,622,496,{.002f,.011f,.008f});
    for (int I=0; I<9; ++I)
    {
        const float K = float(I+1)/9.f;
        C.Rect(48+I*4,55+I*3,612-I*8,486-I*6,{.005f,.016f+K*.043f,.013f+K*.018f});
    }
    for (int I=-5; I<=5; ++I)
        C.Rect(TubeX+Division*I-1,TubeY-4*Division,2,8*Division,I ? Grid : Axis);
    for (int I=-4; I<=4; ++I)
        C.Rect(TubeX-5*Division,TubeY+Division*I-1,10*Division,2,I ? Grid : Axis);
    for (int I=-24; I<=24; ++I)
    {
        C.Rect(TubeX+Division*I/5-1,TubeY-5,2,10,Axis);
        if (FMath::Abs(I)<20) C.Rect(TubeX-5,TubeY+Division*I/5-1,10,2,Axis);
    }

    // The amber reference breaks at equal distances along its curve. The operator's
    // green trace stays continuous even on the steepest parts of the waveform.
    auto Trace = [&](int Frequency, int Phase, int Amplitude, bool Dashed)
    {
        const FLinearColor Light = Dashed ? Reference : Phosphor;
        const FLinearColor Halo = Dashed ? FLinearColor(.27f,.17f,.033f) : FLinearColor(.046f,.39f,.154f);
        const int Samples = 40*Frequency;
        double Distance = 0, X = 0, Y = 0;
        for (int I=0; I<=Samples; ++I)
        {
            const double T = double(I)/Samples;
            const double NextX = TubeX + (T-.5)*10*Division;
            const double NextY = TubeY - Division*.5*Amplitude * FMath::Sin(2.*UE_DOUBLE_PI*(Frequency*T+Phase/12.));
            if (I>0)
            {
                Distance += FVector2D(NextX-X,NextY-Y).Size();
                if (!Dashed || FMath::Fmod(Distance,47.)<28.)
                {
                    C.Line(X,Y,NextX,NextY,11,Halo);
                    C.Line(X,Y,NextX,NextY,5.5,Light);
                }
            }
            X = NextX;
            Y = NextY;
        }
    };
    if (!Solved()) Trace(Goal(0),Goal(1),Goal(2),true);
    Trace(Value(0),Value(1),Value(2),false);
}
