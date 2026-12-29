#pragma once

#include "CoreMinimal.h"

struct FLabInput;
struct FLabCanvas;

// One passive, isolated patch panel per machine. The host supplies the signal interlock.
class FPatchBay
{
  public:
    void Reset();
    void Update(const FLabInput& Input);
    void Draw(FLabCanvas& C) const;
    bool Solved() const { return Connected() == Count; }
    bool Failed() const { return FaultTime > 0; }
    bool Holding() const { return Held != INDEX_NONE; }
    int Connected() const;
    FVector2D Socket(bool Right, int Index) const;
    int Destination(int Left) const;
    int Link(int Left) const;
#if !UE_BUILD_SHIPPING
    void PrepareTest() { Reset(); for (int I=0;I<3;++I) Links[I]=Destination(I); }
#endif

  private:
    static constexpr int Count = 3;
    // Socket IDs are 0..2 on the feed rail and 3..5 on the load rail.
    int Links[Count] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};
    int Held = INDEX_NONE;
    int Hot = INDEX_NONE;
    int FaultLeft = INDEX_NONE;
    int FaultRight = INDEX_NONE;
    double FaultTime = 0;
    bool Enabled = false;
    FVector2D Cursor = FVector2D::ZeroVector;

    int Occupant(int Id) const;
    int Hit(FVector2D Point) const;
};
