#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FactoryWorld.generated.h"

UCLASS()
class UFactoryWorld final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
  public:
    bool DoesSupportWorldType(EWorldType::Type Type) const override;
    void Tick(float DeltaSeconds) override;
    TStatId GetStatId() const override;
    void Deinitialize() override;
    void AddStation(class AFactoryStation* Station);

  private:
    TSharedPtr<class FFactoryGame> Game;
    double RetryAt = 0;
};
