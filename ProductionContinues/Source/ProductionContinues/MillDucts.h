#pragma once

#include "MillPlan.h"

// All route points are centreline XY and absolute walking sill Z in centimetres.
// DuctRun bounds include the fitting at both ends. Turn = 0 (X), 1 (Y) or 2 (riser).
namespace MillDucts
{
    constexpr int32 Size = 150;
    constexpr int32 Half = Size/2;
    PRODUCTIONCONTINUES_API FIntVector Snap(const FMillPlan& Plan, FIntVector Point, int32 Radius=80);

    // Input points are already snapped. Returns unassigned segments so preview,
    // validation and a single undoable commit can share the exact same route.
    PRODUCTIONCONTINUES_API bool Route(const FMillPlan& Plan, FIntVector Start, FIntVector End,
                                     TArray<FMillItem>& Runs, FString& Reason);

    PRODUCTIONCONTINUES_API bool ClearSpan(const FMillPlan& Plan,const FMillItem& I);

    // Joined legacy vents use the same clipped panels as the new network.
    PRODUCTIONCONTINUES_API bool Connected(const FMillPlan& Plan, const FMillItem& Vent);
    PRODUCTIONCONTINUES_API bool CutsWall(const FMillItem& Run, bool AlongY, int32 Line);
}
