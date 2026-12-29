#pragma once

#include "LabSurface.h"

// One independent instrument per station. The phase switch advances in 30 degree steps.
class FSignalScope
{
  public:
    FSignalScope() { Reset(); }
    void Setup(FFactoryGame &G, FLabSurface &Panel, FVector Center, FRotator Facing);
    void Reset();
    bool Update(const FLabInput &Input);
    void Draw(FLabCanvas &C) const;
    bool Solved() const;

    // Panel coordinates and detents, also used to aim and verify the in-world smoke test.
    FVector2D Target(int Control) const;
    double DialDepth() const { return 5.3; }
    int Focused() const { return Focus; }
    int Value(int Control) const;
    int Goal(int Control) const;
#if !UE_BUILD_SHIPPING
    void PrepareTest();
#endif

  private:
    int Detents[3] = {};
    int Focus = INDEX_NONE;
    FLabParts Knobs[3], Lamps[3];
    FTransform Mount = FTransform::Identity;
    double Spindle[3] = {};
    void SetDial(int Control, int Position, bool Snap);
    void Turn(int Control, double Position);
    bool ReadWheel(const FLabInput &Input);
};
