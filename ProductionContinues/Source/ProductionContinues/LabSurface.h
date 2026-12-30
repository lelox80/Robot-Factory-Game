#pragma once
#include "CoreMinimal.h"

class FFactoryGame;
class UCanvas;
class UTexture;
class UTexture2D;
class UTextureRenderTarget2D;
class AStaticMeshActor;
class USceneCaptureComponent2D;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

namespace Lab
{
USceneCaptureComponent2D* VideoFeed(FFactoryGame* G,FVector Lens,FRotator Aim);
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
    bool Use=false;
    int Wheel=0;
    FVector2D Parallax=FVector2D::ZeroVector;
    FVector2D AtDepth(double OutwardCm) const { return Point+Parallax*OutwardCm; }
    double Dt=0;
};

// One fixture per moving assembly. Repeated pieces of the same finish share a draw.
// X points into the case, Y to the right, Z up. Dimensions are centimetres.
struct FLabParts
{
    void Init(FFactoryGame& Game,FVector Center,FRotator Facing);
    void Box(FVector Pos,FVector Size,FLinearColor Color,FRotator Rot={});
    void Glow(FVector Pos,FVector Size,const TCHAR* Material,FRotator Rot={});
    void Disc(FVector Pos,double Radius,double Depth,FLinearColor Color,FRotator Rot={});
    void Rod(FVector A,FVector B,double Radius,FLinearColor Color);
    void Move(FVector CenterWorld,FRotator FacingWorld);
    FVector Location() const;
    void Show(bool Visible);
    void ResetPieces();
private:
    FFactoryGame* G=nullptr;
    AActor* Root=nullptr;
    struct FBatch
    {
        FLinearColor Color;
        bool Round;
        UInstancedStaticMeshComponent* Pieces;
    };
    TArray<FBatch> Groups;
    TArray<class UStaticMeshComponent*> Lenses;
    int LensCount=0;
    UInstancedStaticMeshComponent* Batch(bool Round,FLinearColor Color);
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
    UMaterialInstanceDynamic* Finish=nullptr;
    void Setup(FFactoryGame& G,FVector Center,FRotator Facing,double Scale=1.,bool Faceplate=false);
    void Phosphor(double X1,double Y1,double X2,double Y2);
    FLabInput Input(FFactoryGame& G,double Dt,bool Allow,double Depth=0.,double Below=25.) const;
    FVector WorldPoint(FVector2D Pixel,double Depth=0.) const;
    void Paint(UTexture2D* Font,TFunctionRef<void(FLabCanvas&)> Draw) const;
};
