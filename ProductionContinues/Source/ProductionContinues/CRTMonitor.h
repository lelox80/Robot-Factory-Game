#pragma once
#include "LabSurface.h"

// Coordinates in cm relative to the mount. Each display has one render
// target with separate UV islands for the picture and printed control panel.
namespace CRTMonitor
{
constexpr double TubeZ=10., DeckZ=-22.5, DeckDepth=6.;
void Install(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing);
void Picture(FLabCanvas& C,UTexture* Film);
void Glaze(FLabCanvas& C);
void Legend(FLabCanvas& C,const FString& Text,double CenterY,double CenterZ,double Size);
}
