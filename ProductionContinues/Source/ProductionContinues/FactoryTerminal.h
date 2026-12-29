#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"
#include "FactoryTerminal.generated.h"

USTRUCT(BlueprintType)
struct FTerminalChoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal")
    FString Label;

    // None stays on this page. A command is independent of navigation.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal")
    FName Destination;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal")
    FName Command;
};

USTRUCT(BlueprintType)
struct FTerminalPage
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal")
    FName PageId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal")
    FString Heading;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal", meta=(MultiLine=true))
    FString Body;

    // A clip reserves the first two rows for transport controls. Body remains its transcript.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal", meta=(Untracked))
    TSoftObjectPtr<USoundBase> Recording;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Terminal", meta=(TitleProperty="Label"))
    TArray<FTerminalChoice> Choices;
};

UCLASS(BlueprintType)
class PRODUCTIONCONTINUES_API UTerminalProgram : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terminal")
    FString Header;

    // First page is home. Address every other page by its stable ID.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terminal", meta=(TitleProperty="PageId"))
    TArray<FTerminalPage> Pages;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTerminalCommand, FName, Command);

// Origin is the centre of the glass, facing local -X. One shared program, separate session per actor.
UCLASS(Blueprintable)
class PRODUCTIONCONTINUES_API AFactoryTerminal : public AActor
{
    GENERATED_BODY()
public:
    AFactoryTerminal();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Terminal")
    TObjectPtr<class UStaticMeshComponent> Screen;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Terminal")
    TObjectPtr<class UStaticMeshComponent> Cabinet;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terminal")
    TObjectPtr<UTerminalProgram> Program;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terminal")
    FName Circuit;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terminal", meta=(ClampMin="1"))
    float Reach = 185.f;

    UPROPERTY(BlueprintAssignable, Category="Terminal")
    FTerminalCommand OnCommand;

    UFUNCTION(BlueprintCallable, Category="Terminal")
    void SetField(FName Key, FString Value);

    UFUNCTION(BlueprintCallable, Category="Terminal")
    void ResetSession();

    // Call once per frame with the gameplay view and one click edge. Returns the command, if any.
    UFUNCTION(BlueprintCallable, Category="Terminal")
    FName Drive(FVector Eye, FVector Aim, APawn* Viewer, bool bCanUse, bool bClick, float Dt);

    UFUNCTION(BlueprintPure, Category="Terminal")
    FName CurrentPage() const;

    int32 Hovered() const { return Hot; }
    bool ConsumedClick() const { return bConsumed; }
    float Elapsed() const { return Cursor; }
    bool Playing() const;
    bool HasClip() const;
    FVector ButtonPosition(int32 Row) const;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(VisibleAnywhere, Category="Terminal")
    TObjectPtr<class UBoxComponent> Hull;

    UPROPERTY(VisibleAnywhere, Category="Terminal")
    TObjectPtr<class UAudioComponent> Speaker;

    UPROPERTY(Transient)
    TObjectPtr<class UTextureRenderTarget2D> Display;

    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> Typeface;

    enum class ETransport : uint8 { Idle, Playing, Paused, Ended };
    ETransport Transport = ETransport::Idle;
    int32 Page = INDEX_NONE, Hot = INDEX_NONE;
    float Cursor = 0;
    bool bDirty = true, bConsumed = false;
    TMap<FName,FString> Fields;
    TMap<FName,int32> Index;
    const FTerminalPage* Content() const;
    FString Format(const FString& Text) const;
    void Open(int32 Next);
    void Stop();
    void PlayClip(bool bRestart);
    void Draw();
    int32 Trace(FVector Eye, FVector Aim, APawn* Viewer) const;
};
