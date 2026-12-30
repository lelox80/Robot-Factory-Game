#pragma once
#include "CoreMinimal.h"

struct FDoorHands
{
    int Contacts=0;
    void Animate(class FFactoryGame& G, const FTransform& Leaf, const FTransform& Cart,
                 double Grip, double Roll, double Side, double Handle, double Travel);
};
