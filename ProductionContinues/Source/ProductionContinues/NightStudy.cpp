#include "Arrival.h"
#include "Components/SpotLightComponent.h"
#include "NightDust.h"
#include "UnrealClient.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR
#include "ImageUtils.h"
#endif

void FArrival::SetupNight()
{
    Factory::InstallNightDust(World);
    // Use the same character light as Workshop. No per-frame transform or second flashlight.
    USpotLightComponent *Lamp = Pawn->FindComponentByClass<USpotLightComponent>();
    if (!Lamp)
    {
        Lamp = NewObject<USpotLightComponent>(Pawn);
        Lamp->SetupAttachment(Camera);
        Lamp->RegisterComponent();
    }
    Lamp->AttachToComponent(Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Lamp->SetRelativeLocation(FVector(8, 8, -8));
    Lamp->SetLightColor(FLinearColor(1.f,.84f,.63f));
    Lamp->SetAttenuationRadius(1150);
    Lamp->SetInnerConeAngle(8);
    Lamp->SetOuterConeAngle(24);
    Lamp->SetCastShadows(true);
    Lamp->SetVolumetricScatteringIntensity(.15f);
    // Bounded falloff keeps paint and small labels legible at arm's length.
    Lamp->SetUseInverseSquaredFalloff(false);
    Lamp->SetLightFalloffExponent(2.1f);
    Lamp->SetIntensity(4.1f);
    Torch = Lamp;
}

FString FArrival::MenuValue(FName Command) const
{
#if !UE_BUILD_SHIPPING
    if (Command == "yardFinish")
    {
        static const TCHAR *Names[] = { TEXT("Original"), TEXT("A Lime"), TEXT("B Umber"), TEXT("C Soot"), TEXT("B Umber") };
        return Names[YardFinish];
    }
    if (Command == "umberJPEG")
    {
        if (YardFinish == DefaultYardFinish) return TEXT("Q84");
        return YardFinish == UmberSource ? TEXT("Off") : TEXT("Select B");
    }
#endif
    if (Command == "torch") return Torch.IsValid() && Torch->IsVisible() ? TEXT("On") : TEXT("Off");
    return Worker.Value(Command);
}

void FArrival::Visit(FName Anchor)
{
    if (!Bindings().Contains(Anchor)) return;
    DebugRoute("inspection");
    if (Anchor == "ViewPress" || Anchor == "ViewAisle")
    {
        // Continue production with the same controller used after escaping the belt.
        bEscaped = bActive = true;
        Clock = 12.35;
        Release();
    }
    const auto *Marker = Part(Anchor);
    Place(Marker->GetActorLocation(), Marker->GetActorRotation().Yaw);
    Player->SetControlRotation(Marker->GetActorRotation());
}

#if !UE_BUILD_SHIPPING

static const TCHAR *const YardPlates[] = { TEXT("T_Chalk"), TEXT("T_YardLime"), TEXT("T_YardUmberQ84"),
                                           TEXT("T_YardSoot"), TEXT("T_YardUmber") };

// Compare the outdoor colour plates on demand. Share one instance per Storm finish.
// Interior materials, trim UVs, RMC and normals keep their authored values.
bool FArrival::SetYardFinish(int32 Index)
{
    if (Index < 0 || Index >= static_cast<int32>(UE_ARRAY_COUNT(YardPlates))) return false;
    auto *Plate = Asset<UTexture2D>(FString(TEXT("/Game/Kits/Weathered/")) + YardPlates[Index]);
    if (!Plate) return false;

    TMap<UMaterialInterface*,UMaterialInterface*> Choices;
    for (const TCHAR *Suffix : {TEXT("Paint"), TEXT("Yard"), TEXT("Paving"), TEXT("Water")})
    {
        auto *Parent = Asset<UMaterialInterface>(FString(TEXT("/Game/Kits/Storm/MI_Storm_")) + Suffix);
        if (!Parent) return false;
        UMaterialInterface *Target = Parent;
        if (Index != DefaultYardFinish)
        {
            auto *Preview = UMaterialInstanceDynamic::Create(Parent, World);
            Preview->SetTextureParameterValue(TEXT("Yard albedo"), Plate);
            if (Preview->K2_GetTextureParameterValue(TEXT("Yard albedo")) != Plate) return false;
            Target = Preview;
        }
        Choices.Add(Parent, Target);
    }

    int32 Count = 0;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        auto *Comp = It->GetStaticMeshComponent();
        if (!Comp || !Comp->GetStaticMesh()) continue;
        auto *Current = Comp->GetMaterial(0);
        auto *Prev = Cast<UMaterialInstanceDynamic>(Current);
        if (auto *Swap = Choices.Find(Prev ? Prev->Parent.Get() : Current))
        {
            Comp->SetMaterial(0,*Swap);
            ++Count;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("Yard finish %d on %d exterior components"), Index, Count);
    if (!Count) return false;
    YardFinish = Index;
    return true;
}

void FArrival::FinishReviewStep()
{
    ++ReviewFrame;
#if WITH_EDITOR
    // Optional art captures, opt-in and editor only. Keep the sources outside cooked content.
    static const bool Canopy = FParse::Param(FCommandLine::Get(), TEXT("CanopyReview"));
    static const bool PlateTest = FParse::Param(FCommandLine::Get(), TEXT("GatePlateReview"));
    if (Canopy || PlateTest)
    {
        auto Capture = [](const FString &Name) {
            FScreenshotRequest::RequestScreenshot(Name, false, false);
        };
        if (ReviewFrame == 1) Expect(FApp::CanEverRender(), TEXT("rendered art review"));
        if (Canopy)
        {
            // Look from the existing arrival position along the drive and towards both fences.
            if (ReviewFrame == 2) Player->SetControlRotation({20,-102,0});
            if (ReviewFrame == 98) Capture(TEXT("Tree-Road"));
            if (ReviewFrame == 104) Player->SetControlRotation({21,-50,0});
            if (ReviewFrame == 166) Capture(TEXT("Tree-Fence"));
            if (ReviewFrame == 171) Player->SetControlRotation({22,66,0});
            if (ReviewFrame == 232) Capture(TEXT("Tree-Yard"));
            if (ReviewFrame == 238) Player->SetControlRotation({28,149,0});
            if (ReviewFrame == 302) Capture(TEXT("Tree-Sky"));
        }
        if (ReviewFrame == 312 && !PlateTest) FinishTest();
        if (!PlateTest || ReviewFrame < 315) return;
        const int32 Pass = (ReviewFrame-315)/112;
        const int32 TickInPass = (ReviewFrame-315)%112;
        if (Pass >= 3)
        {
            FinishTest();
            return;
        }
        int32 Quality = Pass == 1 ? 97 : 92;
        if (Pass) FParse::Value(FCommandLine::Get(), Pass == 1 ? TEXT("GateQualityA=") : TEXT("GateQualityB="), Quality);
        const FString Id = Pass ? FString::Printf(TEXT("Q%d"), Quality) : TEXT("Original");
        auto *GateMesh = Part("Gate")->GetStaticMeshComponent();
        if (TickInPass == 0)
        {
            auto *Tex = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectSavedDir()/TEXT("GatePlates")/(Id+TEXT(".png")));
            if (!Tex || Tex->GetSizeX()!=2048 || Tex->GetSizeY()!=1024)
            {
                Expect(false, TEXT("gate colour plate must be 2048 by 1024"));
                FinishTest();
                return;
            }
            Tex->Filter = TF_Nearest;
            Tex->UpdateResource();
            auto *MID = GateMesh->CreateDynamicMaterialInstance(0);
            MID->SetTextureParameterValue(TEXT("Yard albedo"),Tex);
            Expect(MID->K2_GetTextureParameterValue(TEXT("Yard albedo"))==Tex, TEXT("single gate plate bound"));
            Place(Part("Gate")->GetActorLocation()+FVector(-288,-18,100),3.5);
            Player->SetControlRotation({-4,3.5,0});
        }
        if (TickInPass == 47) Capture(TEXT("Gate-")+Id);
        if (TickInPass == 54) Place(Part("Gate")->GetActorLocation()+FVector(-116,-33,100),0);
        if (TickInPass == 103) Capture(TEXT("Detail-")+Id);
        return;
    }
#endif
    const int32 Slot = (ReviewFrame-1)/182;
    const int32 Frame = (ReviewFrame-1)%182;
    auto Shot = [this](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Finish-%d-%s"), YardFinish, Name), false, false);
    };
    static constexpr int32 Sequence[] = {DefaultYardFinish, UmberSource, 3, 0, 1};
    auto Shortcut = [this](const FKey &Key) {
        Pressed.Add(Key);
        Navigate();
        Pressed.Reset();
    };
    if (Slot < static_cast<int32>(UE_ARRAY_COUNT(Sequence)))
    {
        if (Frame == 0)
        {
            if (Slot == 1) Shortcut(EKeys::PageUp);
            else if (Slot != 0) Shortcut(EKeys::Home);
            if (Slot > 0) Action("reset");
            Expect(YardFinish == Sequence[Slot], TEXT("yard finish selected"));
            const auto *Surface = Part("Gate")->GetStaticMeshComponent()->GetMaterial(0);
            UTexture *Albedo = nullptr;
            Expect(Surface && Surface->GetTextureParameterValue(FName(TEXT("Yard albedo")), Albedo) &&
                   Albedo && Albedo->GetName() == YardPlates[YardFinish], TEXT("gate uses selected colour plate"));
            if (Slot < 2)
                Expect(MenuValue("umberJPEG") == (Slot ? TEXT("Off") : TEXT("Q84")), TEXT("Umber JPEG menu state"));
        }
        if (Slot == 0 && Frame == 3)
        {
            bOpen = true;
            Shortcut(EKeys::PageUp);
            Expect(YardFinish == UmberSource && Rows[Selected].Action=="umberJPEG", TEXT("Page Up shows source Umber"));
            Shortcut(EKeys::Enter);
            Expect(YardFinish == DefaultYardFinish, TEXT("Enter restores Q84"));
        }
        if (Slot == 0 && Frame == 14) FScreenshotRequest::RequestScreenshot(TEXT("Umber-Menu"),true,false);
        if (Slot == 0 && Frame == 17) bOpen = false;
        if (Frame == 77) Shot(TEXT("Gate"));
        if (Slot < 2 && Frame == 84) Place(Part("Gate")->GetActorLocation()+FVector(-116,-33,100),0);
        if (Slot < 2 && Frame == 103) Shot(TEXT("Detail"));
        if (Frame == 107)
        {
            const FVector Center = Part("Gate")->GetActorLocation();
            Place(Center+FVector(-486,-70,100),6);
            Player->SetControlRotation({2,6,0});
        }
        if (Frame == 128) Shot(TEXT("Paint"));
        if (Frame == 133) Action("call");
        if (Frame == 174) Shot(TEXT("Call"));
        return;
    }
    if (Frame == 0)
    {
        Shortcut(EKeys::Home);
        Expect(YardFinish == DefaultYardFinish && Rows[Selected].Action=="yardFinish", TEXT("Home restores Umber exterior"));
        Expect(!Cast<UMaterialInstanceDynamic>(Part("Gate")->GetStaticMeshComponent()->GetMaterial(0)),
               TEXT("gate restored to authored material"));
        Action("reset");
    }
    if (Frame == 5 || Frame == 85 || Frame == 151 || Frame == 167)
    {
        bool Found = false;
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            UStaticMesh *Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
            if (!Mesh || Mesh->GetPathName() != TEXT("/Game/Arrival/Works/Car.Car")) continue;
            const auto Pose = It->GetActorTransform();
            const bool Detail = Frame >= 151;
            const double Side = Frame == 167 ? -1. : 1.;
            const auto Center = Pose.TransformPosition(Detail ? FVector(214,60*Side,66) : FVector(0,0,85));
            const auto At = Pose.TransformPosition(Detail ? FVector(314,109*Side,100) : FVector(Frame == 5 ? -425 : 402, 320, 100));
            const auto Aim = (Center - (At + FVector(0,0,66))).Rotation();
            Place(At,Aim.Yaw);
            Player->SetControlRotation(Aim);
            Found = true;
            break;
        }
        Expect(Found, TEXT("arrival estate present"));
    }
    if (Frame == 72) Shot(TEXT("Rear"));
    if (Frame == 149) Shot(TEXT("Front"));
    if (Frame == 165) Shot(TEXT("LampR"));
    if (Frame == 180) Shot(TEXT("LampL"));
    if (Frame == 181)
    {
        UE_LOG(LogTemp, Display, TEXT("Finish review finished"));
        FinishTest();
    }
}

void FArrival::ReviewStep()
{
    ++ReviewFrame;
    auto Shot = [](const TCHAR *Name) {
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Night-")) + Name, false, false);
    };
    switch (ReviewFrame)
    {
    case 105: Shot(TEXT("Gate")); break;
    case 112: Action("call"); break;
    case 155: Shot(TEXT("Call")); break;
    case 160: Visit("ViewStaff"); break;
    case 210: Shot(TEXT("Staff")); break;
    case 215: Action("torch"); break;
    case 250: Shot(TEXT("Torch")); break;
    case 256: Action("torch"); Visit("ViewPress"); break;
    case 302: Shot(TEXT("Press")); break;
    case 315: Visit("ViewAisle"); break;
    case 368: Shot(TEXT("Aisle")); break;
    case 380: Action("bridge"); break;
    case 427: Shot(TEXT("Bridge")); break;
    case 437: Action("throw"); break;
    case 442: Player->SetControlRotation({22,-30,0}); break;
    case 485: Shot(TEXT("Stairs")); break;
    case 491: Action("reset"); break;
    case 499: Player->SetControlRotation({45,-96,0}); break;
    case 553: Shot(TEXT("Sky")); break;
    case 559: Player->SetControlRotation({89,-96,0}); break;
    case 614: Shot(TEXT("Zenith")); break;
    case 621: Player->SetControlRotation({29,-36,0}); break;
    case 678: Shot(TEXT("Pipes")); break;
    case 690:
        UE_LOG(LogTemp,Display,TEXT("Night review finished"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        break;
    }
}
#endif
