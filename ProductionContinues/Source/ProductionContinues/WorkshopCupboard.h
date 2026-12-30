#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
struct FLabParts;

void BuildWorkshopCupboard(FLabParts& Parts);
int PoseWorkshopShoulder(FFactoryGame& Game,FVector Base,double Direction,double Weight,double Load,double Travel);
