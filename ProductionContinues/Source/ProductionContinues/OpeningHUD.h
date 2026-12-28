#pragma once

#include "CoreMinimal.h"

// Owned by one scenario. The viewport widget never keeps the world alive.
class FOpeningHUD
{
    TSharedPtr<class SOpeningPrompt> Prompt;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
public:
    ~FOpeningHUD();
    void Attach(UWorld* World);
    void Draw(const FString& Hint, double Hold, double Reserve, int Health, double Dt, bool Suppressed, bool Reading, bool Sight);
};
