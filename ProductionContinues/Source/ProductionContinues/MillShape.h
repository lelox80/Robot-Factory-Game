#pragma once
#include "MillPlan.h"

namespace MillShape
{
    PRODUCTIONCONTINUES_API bool Set(FMillItem& I,TArray<FIntPoint> World,FString& Reason);
    PRODUCTIONCONTINUES_API bool Valid(const FMillItem& I);
    PRODUCTIONCONTINUES_API bool Contains(const FMillItem& I,double X,double Y);
    PRODUCTIONCONTINUES_API bool Intersects(const FMillItem& A,const FMillItem& B);
    PRODUCTIONCONTINUES_API bool Encloses(const FMillItem& Room,const FMillItem& Item);
    PRODUCTIONCONTINUES_API TArray<FIntVector> Triangles(const FMillItem& Room);
    PRODUCTIONCONTINUES_API double Area(const FMillItem& Room);
    PRODUCTIONCONTINUES_API FVector2D Label(const FMillItem& Room);
    PRODUCTIONCONTINUES_API bool Rectangles(const FMillItem& Room,TArray<FIntRect>& Parts);
}
