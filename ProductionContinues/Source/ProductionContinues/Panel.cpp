#include "Workshop.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FLinearColor Background(.012f, .019f, .032f), White(.95f, .97f, 1), Muted(.48f, .59f, .72f);
const FLinearColor Cyan(.05f, .87f, 1), Amber(1, .51f, .09f), Red(1, .12f, .1f), Wall(.14f, .20f, .27f);
struct FPanel
{
    UCanvas *Canvas;
    UFont *Font;
    void Text(double X, double Y, const FString &Label, FLinearColor Color = White, double Scale = 2)
    {
        Canvas->K2_DrawText(Font, Label, {X, Y}, {Scale, Scale}, Color, 0, FLinearColor::Black, {1, 1}, false,
                            true);
    }
    void Line(FVector2D A, FVector2D B, FLinearColor Color, double Width = 3)
    {
        Canvas->K2_DrawLine(A, B, Width, Color);
    }
};
void Paint(UWorld *World, UTextureRenderTarget2D *Target, TFunctionRef<void(UCanvas *)> Draw)
{
    if (!Target)
        return;
    UKismetRenderingLibrary::ClearRenderTarget2D(World, Target, Background);
    FDrawToRenderTargetContext Context;
    FVector2D Size;
    UCanvas *Canvas = nullptr;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(World, Target, Canvas, Size, Context);
    if (Canvas)
        Draw(Canvas);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(World, Context);
}
} // namespace
UTextureRenderTarget2D *FFactoryGame::PanelTarget(FName Name)
{
    auto *Mesh = Part(Name)->GetStaticMeshComponent();
    if (auto *Existing = Targets.Find(Name))
    {
        auto *Material = CastChecked<UMaterialInstanceDynamic>(Existing->Get());
        if (Mesh->GetMaterial(0) != Material)
            Mesh->SetMaterial(0, Material);
        return Cast<UTextureRenderTarget2D>(Material->K2_GetTextureParameterValue("Panel"));
    }
    auto *Material =
        Mesh->CreateDynamicMaterialInstance(0, Asset<UMaterialInterface>(TEXT("/Game/Hall/M_DebugPanel")));
    if (!Material)
        return nullptr;
    auto *Target = UKismetRenderingLibrary::CreateRenderTarget2D(World, 720, 720);
    Material->SetTextureParameterValue("Panel", Target);
    Targets.Emplace(Name, TStrongObjectPtr<UObject>(Material));
    return Target;
}
void FFactoryGame::Prompt(const FString &Caption, double Remaining)
{
    bool Saving = Remaining >= 0;
    FString Label = Saving ? TEXT("LEERTASTE") : Caption;
    if (!Saving && LastCaption == Label)
        return;
    LastCaption = Label;
    Hide("Hint", Label.IsEmpty());
    if (Label.IsEmpty())
        return;
    Part("Hint")->SetActorRelativeLocation({19, 0, Saving ? -4.1 : -1.15});
    double Width = Saving ? .081 : FMath::Max(.014, .006 * Label.Len());
    Part("Hint")->SetActorScale3D({1, Width, Saving ? .024 : .012});
    if (!FApp::CanEverRender())
        return;
    auto *Font = Asset<UFont>(TEXT("/Engine/EngineFonts/Roboto"));
    Paint(World, PanelTarget("Hint"), [&](UCanvas *Canvas) {
        if (Saving)
            Canvas->K2_DrawLine({34, 615}, {34 + 652 * Remaining, 615}, 50, Remaining > .33 ? Amber : Red);
        Canvas->K2_DrawText(Font, Label, {360, Saving ? 310. : 360.},
                            Saving ? FVector2D(6.7, 26) : FVector2D(.32 / Width, 23), Saving ? White : Amber, 0,
                            FLinearColor::Black, {1, 1}, true, true);
    });
}
void FFactoryGame::DrawPanel(double Dt)
{
    int Mode = bOpen ? 1 : (bNoise || bVision ? 2 : 0);
    Hide("Menu", Mode == 0);
    if (Mode != PanelMode)
    {
        PanelMode = Mode;
        Refresh = 0;
    }
    if (!Mode || !FApp::CanEverRender())
        return;
    Refresh -= Dt;
    if (Refresh > 0)
        return;
    Refresh = .08;
    int Width = 0, Height = 0;
    Player->GetViewportSize(Width, Height);
    FVector Location, Corner, Centre;
    if (!Width || !Height || !Player->DeprojectScreenPositionToWorld(0, 0, Location, Corner) ||
        !Player->DeprojectScreenPositionToWorld(Width * .5, Height * .5, Location, Centre))
        return;
    double Units = 19 * tan(acos(FMath::Clamp(Corner | Centre, .01, 1.))) / FVector2D(Width, Height).Size();
    double Side = FMath::Min(Width, Height) * Units * (bOpen ? 1.57 : .66);
    Part("Menu")->SetActorRelativeLocation(
        bOpen ? FVector(19, 0, 0) : FVector(19, -Width * Units * .84 + Side / 2, Height * Units * .84 - Side / 2));
    Part("Menu")->SetActorScale3D({1, Side / 64, Side / 50});
    Paint(World, PanelTarget("Menu"), [&](UCanvas *Canvas) {
        if (bOpen)
            Menu(Canvas);
        else
            Radar(Canvas);
    });
}
void FFactoryGame::Menu(UCanvas *Canvas)
{
    FPanel Panel{Canvas, Asset<UFont>(TEXT("/Engine/EngineFonts/Roboto"))};
    Panel.Text(30, 40, TEXT("Debug-Menü"), White, 2.6);
    Panel.Text(473, 40, TEXT("F1   Schließen"), Muted);
    int First = Selected, Space = 82;
    while (First > 0)
    {
        int Cost = Rows[First].Group == Rows[First - 1].Group ? 40 : 82;
        if (Space + Cost > 575)
            break;
        Space += Cost;
        --First;
    }
    double Y = 52;
    for (int i = First; i < Rows.Num(); ++i)
    {
        auto &Row = Rows[i];
        bool Heading = i == First || Rows[i - 1].Group != Row.Group;
        if (Y + (Heading ? 82 : 40) > 627)
            break;
        if (Heading)
        {
            Y += 42;
            Panel.Text(32, Y, Row.Group.ToUpper(), Cyan, 1.65);
        }
        Y += 40;
        if (i == Selected)
            Panel.Line({20, Y}, {700, Y}, FLinearColor(.014f, .075f, .13f), 38);
        Panel.Text(44, Y, Row.Key.GetDisplayName().ToString(), Cyan);
        Panel.Text(104, Y, Row.Label);
        auto Value = [&](bool On) { Panel.Text(606, Y, On ? TEXT("AN") : TEXT("AUS"), On ? Cyan : Muted); };
        if (Row.Action == "noise")
            Value(bNoise);
        if (Row.Action == "vision")
            Value(bVision);
        if (Row.Action == "lethal")
            Value(bLethal);
        if (Row.Action == "lighting")
            Value(bLighting);
        if (Row.Action == "fast")
            Panel.Text(606, Y, bFast ? TEXT("2x") : TEXT("1x"));
        if (Row.Action == "fisheye")
            Panel.Text(557, Y, Lens == 0 ? TEXT("Aus") : Lens == 1 ? TEXT("Original") : TEXT("Invers"), Cyan);
    }
    Panel.Line({24, 645}, {696, 645}, Wall, 2);
    Panel.Text(30, 680, TEXT("↑ ↓  Auswahl     ← →  Bereich     Enter  Ausführen"), Muted, 1.8);
}
void FWorkshop::Radar(UCanvas *Canvas)
{
    FPanel Panel{Canvas, Asset<UFont>(TEXT("/Engine/EngineFonts/Roboto"))};
    bool Active = Robot.Frame >= 216;
    FVector2D Center(360, 360), Origin(Eye.X, Eye.Y);
    double Distance = Active ? (Robot.Position - Origin).Size() : 0;
    double Scale = 275 / FMath::Max3(630., bNoise ? NoiseRadius * 1.07 : 0., Distance * 1.12);
    auto Project = [&](FVector2D Point) { return Center + (Point - Origin) * Scale; };
    for (auto &Box : FRobot::Cover)
    {
        auto A = Project(Box.Min), B = Project(Box.Max);
        double L = FMath::Max(8., A.X), R = FMath::Min(712., B.X), T = FMath::Max(76., A.Y),
               Bottom = FMath::Min(644., B.Y);
        double W = R - L, H = Bottom - T;
        if (W <= 0 || H <= 0)
            continue;
        if (W >= H)
            Panel.Line({L + H / 2, T + H / 2}, {R - H / 2 + .1, T + H / 2}, Wall, H);
        else
            Panel.Line({L + W / 2, T + W / 2}, {L + W / 2, Bottom - W / 2}, Wall, W);
    }
    auto RobotPoint = Project(Robot.Position);
    FLinearColor Color = Robot.bVisible ? Red : Amber;
    if (bVision && Active)
    {
        for (int i = 0; i <= 30; ++i)
        {
            double Angle = Robot.Heading + FRobot::HalfFOV * (i / 15. - 1);
            FVector2D Direction(cos(Angle), sin(Angle));
            double Reach = FMath::Min((Direction.X > 0 ? 710 - RobotPoint.X : RobotPoint.X - 10) /
                                          FMath::Max(FMath::Abs(Direction.X), 1e-6),
                                      (Direction.Y > 0 ? 644 - RobotPoint.Y : RobotPoint.Y - 76) /
                                          FMath::Max(FMath::Abs(Direction.Y), 1e-6));
            double Fraction =
                FRobot::FirstBlock(Robot.Position, Robot.Position + Direction * (Reach / Scale), FRobot::Cover);
            Panel.Line(RobotPoint, RobotPoint + Direction * (Reach * FMath::Min(1., Fraction)), Color,
                       i == 0 || i == 30 ? 6 : 2);
        }
    }
    if (bNoise && NoiseRadius > 0)
    {
        double Radius = NoiseRadius * Scale;
        auto Prev = Center + FVector2D(Radius, 0);
        for (int i = 1; i <= 80; ++i)
        {
            double Angle = UE_DOUBLE_PI * i / 40;
            auto Point = Center + FVector2D(cos(Angle), sin(Angle)) * Radius;
            Panel.Line(Prev, Point, Cyan, 5);
            Prev = Point;
        }
    }
    if (Active)
        Panel.Line(RobotPoint - FVector2D(10, 0), RobotPoint + FVector2D(10, 0), Color, 20);
    Panel.Line(Center, Center + FVector2D(Forward.X, Forward.Y).GetSafeNormal() * 34, White, 7);
    Panel.Line({350, 360}, {370, 360}, Cyan, 20);
    if (bNoise)
        Panel.Text(24, 38, FString::Printf(TEXT("Lärm  %g m"), NoiseRadius / 100), Cyan, 3);
    if (bVision)
        Panel.Text(366, 38, TEXT("Sicht  100°"), Amber, 3);
    FString Status = TEXT("Roboter inaktiv");
    if (Active)
    {
        Status = FString::Printf(TEXT("%.1f m   "), Distance / 100);
        if (Robot.bVisible && Robot.bHeard)
            Status += TEXT("Sieht und hört dich");
        else if (Robot.bVisible)
            Status += TEXT("Sichtkontakt");
        else if (Robot.bHeard)
            Status += TEXT("Hört dich");
        else
            Status += Robot.Last.IsSet() ? TEXT("Sucht dich") : TEXT("Patrouille");
    }
    Panel.Text(24, 680, Status, White, 2.7);
}
