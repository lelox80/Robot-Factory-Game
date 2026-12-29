#include "PatchBay.h"
#include "LabSurface.h"

void FPatchBay::Reset()
{
    *this = FPatchBay{};
}

FVector2D FPatchBay::Socket(bool Right, int Index) const
{
    return FVector2D(Right ? 746 : 310, 214 + 164 * Index);
}

int FPatchBay::Destination(int Left) const
{
    // The stamped feed letters are in alphabetical order before the loom crosses.
    constexpr int Loom[Count] = {2, 0, 1};
    return Left >= 0 && Left < Count ? Loom[Left] : INDEX_NONE;
}

int FPatchBay::Link(int Left) const
{
    return Left >= 0 && Left < Count ? Links[Left] : INDEX_NONE;
}

int FPatchBay::Connected() const
{
    int Total = 0;
    for (int Cable : Links)
        if (Cable != INDEX_NONE) ++Total;
    return Total;
}

int FPatchBay::Occupant(int Id) const
{
    if (Id < Count) return Link(Id) == INDEX_NONE ? INDEX_NONE : Id;
    for (int Left = 0; Left < Count; ++Left)
        if (Links[Left] == Id - Count) return Left;
    return INDEX_NONE;
}

int FPatchBay::Hit(FVector2D Point) const
{
    for (int Id = 0; Id < Count * 2; ++Id)
        if ((Point - Socket(Id >= Count, Id % Count)).SizeSquared() <= 74 * 74)
            return Id;
    return INDEX_NONE;
}

void FPatchBay::Update(const FLabInput& Input)
{
    Enabled = Input.Enabled;
    FaultTime = FMath::Max(0., FaultTime - Input.Dt);
    Hot = Input.Hover && Enabled && !Solved() ? Hit(Input.Point) : INDEX_NONE;
    if (!Enabled || !Input.Hover || Solved())
    {
        Held = INDEX_NONE;
        return;
    }

    Cursor = Input.Point;
    const int Existing = Occupant(Hot);
    if (Input.Right)
    {
        // Dropping a lead must never disturb another connection beneath the pointer.
        if (!Holding() && Existing != INDEX_NONE) Links[Existing] = INDEX_NONE;
        Held = INDEX_NONE;
        FaultTime = 0;
        return;
    }
    if (!Input.Left || Hot == INDEX_NONE || Existing != INDEX_NONE) return;
    FaultTime = 0;
    if (!Holding() || (Held < Count) == (Hot < Count))
    {
        Held = Held == Hot ? INDEX_NONE : Hot;
        return;
    }

    const int Left = Held < Count ? Held : Hot;
    const int Right = (Held < Count ? Hot : Held) - Count;
    Held = INDEX_NONE;
    if (Destination(Left) != Right)
    {
        FaultLeft = Left;
        FaultRight = Right;
        FaultTime = 1.3;
        return;
    }
    Links[Left] = Right;
    Hot = INDEX_NONE;
}

namespace
{
const FLinearColor Black(.004f,.006f,.006f), Steel(.115f,.13f,.115f), Rim(.33f,.34f,.275f);
const FLinearColor Ivory(.92f,.86f,.66f), Yellow(1.f,.62f,.09f), Mint(.18f,.98f,.54f);
const FLinearColor Fault(1.f,.18f,.06f);
const FLinearColor Insulation[] = {
    FLinearColor(.9f,.205f,.025f), FLinearColor(.06f,.48f,.78f), FLinearColor(.58f,.52f,.34f)
};

void Screw(FLabCanvas& C, int X, int Y)
{
    C.Disc(X,Y,12,Black);
    C.Disc(X,Y,9,Rim);
    C.Line(X-6,Y+4,X+6,Y-4,4,Black);
}

// Draw the whole jacket before its highlight so that bends and crossings stay continuous.
void Wire(FLabCanvas& C, FVector2D A, FVector2D B, FLinearColor Tint, bool Fixed)
{
    constexpr int Steps = 12;
    FVector2D Path[Steps+1];
    for (int I=0; I<=Steps; ++I)
    {
        const double T = double(I)/Steps;
        const double Ease = T*T*(3.-2.*T);
        const double Sag = Fixed ? 0. : FMath::Min(56., (B-A).Size()*.15) * 4*T*(1.-T);
        Path[I] = FVector2D(A.X+(B.X-A.X)*T, A.Y+(B.Y-A.Y)*Ease+Sag);
    }
    auto Stroke = [&](double Offset, double Width, FLinearColor Color)
    {
        for (int I=1; I<=Steps; ++I)
        {
            const FVector2D D = (Path[I]-Path[I-1]).GetSafeNormal() * 1.5;
            const FVector2D From = Path[I-1]-D;
            const FVector2D To = Path[I]+D;
            C.Line(From.X,From.Y+Offset,To.X,To.Y+Offset,Width,Color);
        }
    };
    Stroke(4,Fixed?22:30,Black);
    Stroke(0,Fixed?16:23,Tint);
    Stroke(-4,Fixed?3:5,FLinearColor::LerpUsingHSV(Tint, Ivory, .35f));
}
}

void FPatchBay::Draw(FLabCanvas& C) const
{
    const int Done = Connected();
    const bool Powered = Enabled && Solved();
    const FLinearColor Status = !Enabled ? Yellow : Failed() ? Fault : Powered ? Mint : Ivory;
    // Recessed powder-coated tray, two bus rails and a replaceable top plate.
    C.Rect(0,0,1024,800,Black);
    C.Rect(12,12,1000,776,Rim);
    C.Rect(18,19,988,763,Steel);
    C.Rect(24,25,976,751,FLinearColor(.068f,.081f,.073f));
    C.Rect(28,27,968,77,Black);
    C.Rect(30,109,964,7,Yellow);
    C.Text(TEXT("PATCH BAY"),65,66,7,Ivory);
    C.Text(FString::Printf(TEXT("%d / 3"),Done),780,66,5,Status);
    for (int I=0; I<Count; ++I)
    {
        C.Rect(571+I*57,44,47,44,Steel);
        C.Rect(576+I*57,49,37,34,I<Done?Mint:Black);
    }
    C.Rect(34,130,956,497,Black);
    C.Rect(41,137,942,483,FLinearColor(.031f,.036f,.033f));
    for (int X : {310,746})
    {
        C.Rect(X-83,134,166,490,Black);
        C.Rect(X-80,136,157,486,Steel);
        C.Rect(X-80,136,5,486,Rim);
        C.Rect(X-62,139,123,480,FLinearColor(.060f,.061f,.047f));
    }
    for (int I=0; I<28; ++I)
    {
        const int X = 45+(I*163)%905;
        C.Rect(X, I%2 ? 623 : 131, 6+I%6*4, 3+(I%3), I%4 ? Steel : Rim);
    }
    for (int Y : {42,754})
        for (int X : {42,982}) Screw(C,X,Y);

    // Trace each exposed feed past the crossover. The output contacts are intentionally neutral.
    for (int Left=Count-1; Left>=0; --Left)
    {
        const int Source = Destination(Left);
        Wire(C,FVector2D(110,Socket(false,Source).Y),Socket(false,Left),Insulation[Source],true);
    }
    for (int Row=0; Row<Count; ++Row)
    {
        const double Y = Socket(true,Row).Y;
        C.Line(746,Y,915,Y,28,Black);
        C.Line(746,Y,915,Y,16,Rim);
        for (int X : {89,921})
        {
            C.Rect(X-37,Y-44,74,88,Black);
            C.Rect(X-33,Y-40,66,80,Ivory);
            C.Text(FString::Printf(TEXT("%c"),'A'+Row),X-17,Y,7,Black);
        }
        C.Rect(126,Y-12,9,24,Black);
        C.Rect(867,Y-12,9,24,Black);
    }
    for (int Left=0; Left<Count; ++Left)
        if (Links[Left]!=INDEX_NONE)
            Wire(C,Socket(false,Left),Socket(true,Links[Left]),Insulation[Links[Left]],false);
    if (Failed())
        Wire(C,Socket(false,FaultLeft),Socket(true,FaultRight),Fault,false);
    if (Holding())
    {
        const FVector2D End(FMath::Clamp(Cursor.X,52.,972.), FMath::Clamp(Cursor.Y,150.,576.));
        Wire(C,Socket(Held>=Count,Held%Count),End,Held<Count?Insulation[Destination(Held)]:Ivory,false);
        C.Disc(End.X,End.Y,21,Black);
        C.Disc(End.X,End.Y,13,Yellow);
    }
    for (int Id=0; Id<Count*2; ++Id)
    {
        const bool Right = Id>=Count;
        const int Row = Id%Count;
        const FVector2D At = Socket(Right,Row);
        const int Cable = Occupant(Id);
        const bool Rejected = Failed() && (Right ? Row==FaultRight : Row==FaultLeft);
        const bool Active = Held==Id || Hot==Id;
        const FLinearColor Ring = Rejected ? Fault : Active ? Yellow : Cable!=INDEX_NONE ? Mint : Rim;
        const double X=At.X, Y=At.Y;
        C.Disc(X,Y+5,66,Black);
        C.Disc(X,Y,63,Ring);
        C.Disc(X,Y,Active?52:56,Steel);
        C.Disc(X,Y,46,Black);
        C.Disc(X,Y,36,Cable!=INDEX_NONE?Insulation[Destination(Cable)]:FLinearColor(.075f,.055f,.027f));
        if (Cable!=INDEX_NONE)
        {
            C.Disc(X,Y,25,Black);
            C.Line(X-12,Y,X-3,Y+11,7,Mint);
            C.Line(X-3,Y+11,X+15,Y-10,7,Mint);
        }
        else if (Rejected)
        {
            C.Line(X-17,Y-17,X+17,Y+17,10,Fault);
            C.Line(X-17,Y+17,X+17,Y-17,10,Fault);
        }
        else
        {
            C.Disc(X,Y,24,Black);
            C.Disc(X,Y,10,Active?Yellow:Rim);
        }
    }
    C.Rect(32,643,960,126,Black);
    const TCHAR* Message = !Enabled ? TEXT("SYNC SIGNAL FIRST") :
        Powered ? TEXT("POWER ON  /  ROBOT READY") :
        Failed() ? TEXT("WRONG FEED  /  TRY AGAIN") :
        Holding() ? TEXT("PICK THE OTHER END") : TEXT("TRACE AND MATCH LETTERS");
    const TCHAR* Hint = !Enabled ? TEXT("USE SIGNAL DIAGNOSTICS") :
        Powered ? TEXT("GO TO TELEPRESENCE") : TEXT("LMB CONNECT    RMB RELEASE");
    C.Text(Message,74,682,5,Status,878);
    C.Text(Hint,74,737,4,Ivory,870);
}
