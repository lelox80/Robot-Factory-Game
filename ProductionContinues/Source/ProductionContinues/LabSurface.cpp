#include "LabSurface.h"
#include "FactoryGame.h"
#include "TerminalFont.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

AStaticMeshActor* Lab::Mesh(FFactoryGame& G,const TCHAR* Path,FVector At,FRotator Rotation,FVector Scale,bool Solid)
{
    auto* A=G.World->SpawnActor<AStaticMeshActor>(At,Rotation);
    A->Tags.Add("WorkshopSystemFixture");
    auto* M=A->GetStaticMeshComponent();
    M->SetMobility(EComponentMobility::Movable);
    M->SetCanEverAffectNavigation(false);
    M->SetStaticMesh(G.Asset<UStaticMesh>(Path));
    M->SetCollisionProfileName(Solid?TEXT("BlockAllDynamic"):TEXT("NoCollision"));
    M->SetCastShadow(false);
    A->SetActorScale3D(Scale);
    return A;
}

AStaticMeshActor* Lab::Box(FFactoryGame& G,FVector Center,FVector Dimensions,FRotator Rotation,
                           const TCHAR* Material,bool Solid)
{
    auto* A=Mesh(G,TEXT("/Engine/BasicShapes/Cube"),Center,Rotation,Dimensions/100.,Solid);
    A->GetStaticMeshComponent()->SetMaterial(0,G.Asset<UMaterialInterface>(
        Material?Material:TEXT("/Engine/BasicShapes/BasicShapeMaterial")));
    return A;
}

void Lab::Tint(AStaticMeshActor* A,FLinearColor Color)
{
    auto* M=A->GetStaticMeshComponent();
    if (auto* Mat=M->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue("Color",Color);
}

void FLabCanvas::Rect(double X,double Y,double W,double H,FLinearColor Color)
{
    Canvas->K2_DrawTexture(nullptr,{X,Y},{W,H},{0,0},{1,1},Color,BLEND_Translucent);
}
void FLabCanvas::Image(UTexture* Source,double X,double Y,double W,double H)
{
    Canvas->K2_DrawTexture(Source,{X,Y},{W,H},{0,0},{1,1},FLinearColor::White,BLEND_Opaque);
}
void FLabCanvas::Line(double X0,double Y0,double X1,double Y1,double Thickness,FLinearColor Color)
{
    Canvas->K2_DrawLine({X0,Y0},{X1,Y1},Thickness,Color);
}
void FLabCanvas::Disc(double X,double Y,double Radius,FLinearColor Color)
{
    // Horizontal two-texel runs match the instrument's low-resolution artwork.
    for (double J=-Radius+1; J<Radius; J+=2)
    {
        const double R=FMath::Sqrt(FMath::Max(0.,Radius*Radius-J*J));
        Rect(X-R,Y+J-1,2*R,2,Color);
    }
}
void FLabCanvas::Text(const FString& Label,double X,double CenterY,double Dot,FLinearColor Color,double Span)
{
    if (Label.IsEmpty()) return;
    const double W=FMath::Min(Dot, Span/(Label.Len()*6.-1.));
    for (TCHAR Ch : Label)
    {
        const int I=(Ch>=32 && Ch<=126?Ch:'?')-32;
        const FVector2D UV(double(I%16)/16.,double(I/16)/8.);
        if (I!=0)
            Canvas->K2_DrawTexture(Font,{FMath::RoundToDouble(X),CenterY-3.5*Dot},{5*W,7*Dot},UV,
                {5./TerminalFont::Width,7./TerminalFont::Height},Color,BLEND_Translucent);
        X+=6*W;
    }
}

void FLabSurface::Setup(FFactoryGame& G,FVector Center,FRotator Facing,double Scale)
{
    Glass=Lab::Mesh(G,TEXT("/Game/Hall/SM_Glass"),Center,Facing,FVector(Scale));
    Glass->Tags.Add("LabGlass");
    auto* M=Glass->GetStaticMeshComponent();
    G.RegisterDisplay(M);
    if (!FApp::CanEverRender()) return;
    auto* Mat=M->CreateDynamicMaterialInstance(0,G.Asset<UMaterialInterface>(TEXT("/Game/Hall/M_DebugPanel")));
    Target=UKismetRenderingLibrary::CreateRenderTarget2D(G.World,1024,800,RTF_RGBA8);
    Mat->SetTextureParameterValue("Panel",Target);
}

FVector FLabSurface::WorldPoint(FVector2D Pixel) const
{
    return Glass->GetActorTransform().TransformPosition({0,(Pixel.X-512)/16.,(400-Pixel.Y)/16.});
}

FLabInput FLabSurface::Input(FFactoryGame& G,double Dt,bool Allow) const
{
    FLabInput In;
    In.Dt=Dt;
    if (!Allow) return In;
    const FTransform T=Glass->GetActorTransform();
    const FVector O=T.InverseTransformPosition(G.Eye);
    const FVector D=T.InverseTransformVector(G.Forward);
    if (O.X>=0 || D.X<=0.01 || -O.X/D.X>185.) return In;
    const FVector P=O-D*(O.X/D.X);
    if (FMath::Abs(P.Y)>32 || FMath::Abs(P.Z)>25) return In;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PanelSight),false,G.Pawn);
    if (G.World->LineTraceTestByChannel(G.Eye,T.TransformPosition(P),ECC_Visibility,Query)) return In;
    In.Hover=true;
    In.Point={512+16*P.Y,400-16*P.Z};
    In.Left=G.Hit(EKeys::LeftMouseButton);
    In.Right=G.Hit(EKeys::RightMouseButton);
    In.HoldLeft=G.Held.Contains(EKeys::LeftMouseButton);
    In.HoldRight=G.Held.Contains(EKeys::RightMouseButton);
    return In;
}
void FLabSurface::Paint(UTexture2D* Font,TFunctionRef<void(FLabCanvas&)> Draw) const
{
    if (!Target || !Font) return;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    FLabCanvas C{nullptr,Font};
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(Glass,Target,C.Canvas,Size,Context);
    if (C.Canvas) Draw(C);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(Glass,Context);
}
