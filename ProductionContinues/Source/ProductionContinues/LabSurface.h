#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class UCanvas;
class UTexture;
class UTexture2D;
class UTextureRenderTarget2D;
class AStaticMeshActor;

namespace Lab
{
AStaticMeshActor* Box(FFactoryGame& Game, FVector Center, FVector Dimensions, FRotator Rotation,
                     const TCHAR* Material, bool Solid=false);
AStaticMeshActor* Mesh(FFactoryGame& Game, const TCHAR* Path, FVector At, FRotator Rotation,
                      FVector Scale=FVector::OneVector, bool Solid=false);
void Tint(AStaticMeshActor* Box, FLinearColor Color);
}

struct FLabInput
{
    FVector2D Point{-10000,-10000};
    bool Hover=false, Left=false, Right=false, HoldLeft=false, HoldRight=false, Enabled=true;
    double Dt=0;
};

struct FLabCanvas
{
    UCanvas* Canvas;
    UTexture2D* Font;
    void Rect(double X,double Y,double W,double H,FLinearColor Color);
    void Line(double X0,double Y0,double X1,double Y1,double Thickness,FLinearColor Color);
    void Text(const FString& Label,double X,double CenterY,double Dot,FLinearColor Color,double Span=1024);
    void Disc(double X,double Y,double Radius,FLinearColor Color);
    void Image(UTexture* Source,double X,double Y,double W,double H);
};

// Local X is into the machine. Pixel positions use the same glass transform for rendering and hits.
struct FLabSurface
{
    AStaticMeshActor* Glass=nullptr;
    UTextureRenderTarget2D* Target=nullptr;
    void Setup(FFactoryGame& G,FVector Center,FRotator Facing,double Scale=1.);
    FLabInput Input(FFactoryGame& G,double Dt,bool Allow) const;
    FVector WorldPoint(FVector2D Pixel) const;
    void Paint(UTexture2D* Font,TFunctionRef<void(FLabCanvas&)> Draw) const;
};
