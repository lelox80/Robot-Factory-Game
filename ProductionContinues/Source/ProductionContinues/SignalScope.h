#pragma once

#include "CoreMinimal.h"

struct FLabInput;
struct FLabCanvas;

// One independent instrument per station. The phase switch advances in 30 degree steps.
class FSignalScope
{
  public:
    FSignalScope() { Reset(); }
    void Reset();
    void Update(const FLabInput &Input);
    void Draw(FLabCanvas &C) const;
    bool Solved() const;

    // Panel coordinates and detents, also used to aim and verify the in-world smoke test.
    FVector2D Target(int Control) const;
    int Value(int Control) const;
    int Goal(int Control) const;
#if !UE_BUILD_SHIPPING
    void PrepareTest() { Reset(); for (int I=0;I<3;++I) Detents[I]=Goal(I); }
#endif

  private:
    int Detents[3] = {};
    int Focus = INDEX_NONE;
    int RepeatDirection = 0;
    double RepeatAfter = 0;
};
