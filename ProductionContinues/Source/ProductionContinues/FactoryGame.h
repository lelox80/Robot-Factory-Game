#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace Factory
{
inline double Smooth(double T, double Start = 0, double End = 1)
{
    return FMath::SmoothStep(Start, End, T);
}
inline double Wrap(double Value, double Period)
{
    return Value - Period * FMath::FloorToDouble(Value / Period);
}
inline FName Indexed(const TCHAR *Prefix, int Index)
{
    return FName(*(FString(Prefix) + FString::FromInt(Index)));
}
struct FMenuRow
{
    FString Group;
    FKey Key;
    FString Label;
    FName Action;
};
enum class EGait
{
    Walk,
    Sprint,
    Sneak,
    Crawl
};
} // namespace Factory

class FFactoryGame
{
  public:
    virtual ~FFactoryGame() = default;
    bool Start(APlayerController *Controller, ACharacter *Character, const FString &Map);
    bool Valid() const;
    void Update(double Dt);
#if !UE_BUILD_SHIPPING
    virtual void TestFrame(int Frame) = 0;
    void Expect(bool Passed, const TCHAR *Check);
    void FinishTest();
    int TestStep = 0;
    bool bTestFailed = false;
#endif
    virtual bool Setup() = 0;
    virtual void Play(double Dt) = 0;
    virtual void Action(FName Command) = 0;
    virtual void Radar(class UCanvas *Canvas) {}
    virtual bool HasDied() const
    {
        return false;
    }
    virtual bool CanOpenMenu() const
    {
        return true;
    }

    APlayerController *Player = nullptr;
    ACharacter *Pawn = nullptr;
    UWorld *World = nullptr;
    UCameraComponent *Camera = nullptr;
    UCharacterMovementComponent *Movement = nullptr;
    FVector Eye, Forward, MeshOrigin;
    FRotator View;
    bool bArrival = false, bLineOnly = false, bOpen = false, bFast = false, bLighting = true;
    bool bNoise = false, bVision = false, bLethal = true;
    double Time = 0, NoiseRadius = 0;
    int Lens = 0;
    TArray<Factory::FMenuRow> Rows;
    int Selected = 0;
    TSet<FKey> Held, Pressed;
    bool Hit(const FKey &Key) const
    {
        return Pressed.Contains(Key);
    }
    bool Require(std::initializer_list<FName> Names);
    bool RequireSeries(const TCHAR *Prefix, int Count);
    AStaticMeshActor *Part(FName Name) const
    {
        return Parts.FindChecked(Name);
    }
    void Move(FName Name, FVector Location);
    void Hide(FName Name, bool Hidden);
    void Show(FName Name, UMaterialInterface *Material);
    void Place(FVector Location, double Yaw);
    void Locomotion(double Dt, bool Concealed = false);
    void SetLens(int Mode);
    void Sound(FName Name, float Volume = .6f, float Pitch = 1);
    void LoadSounds(const FString &Folder, std::initializer_list<FName> Names);
    TMap<FName, USoundBase *> Sounds;
    void Prompt(const FString &Caption, double Remaining = -1);
    void DrawPanel(double Dt);
    void Menu(UCanvas *Canvas);
    void Navigate();
    template <typename T> T *Asset(const FString &Path)
    {
        if (auto *Existing = Assets.Find(Path))
            return Cast<T>(Existing->Get());
        T *Object = LoadObject<T>(nullptr, *Path);
        if (!Object)
        {
            UE_LOG(LogTemp, Error, TEXT("Factory asset missing: %s"), *Path);
            bLoadFailed = true;
            return nullptr;
        }
        Assets.Emplace(Path, TStrongObjectPtr<UObject>(Object));
        return Object;
    }

  private:
    TMap<FName, AStaticMeshActor *> Parts;
    TMap<FString, TStrongObjectPtr<UObject>> Assets;
    bool bLoadFailed = false;
    Factory::EGait Gait = Factory::EGait::Walk, Stance = Factory::EGait::Walk;
    double HoldTime = -1, StandingHeight = 0, EyeDrop = 0, StepDistance = 0;
    bool bLeftStep = false;
    UMaterialInterface *Lenses[3] = {};
    void ChangeStance(Factory::EGait Desired);
    class UTextureRenderTarget2D *PanelTarget(FName Name);
    TMap<FName, TStrongObjectPtr<UObject>> Targets;
    FString LastCaption;
    double Refresh = 0;
    int PanelMode = 0;
    TSet<FKey> PreviousKeys;
};
