#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactoryStation.generated.h"

class FFactoryGame;
class FRobot;
struct FServiceLab;

UENUM(BlueprintType,meta=(ScriptName="FactoryStationKind"))
enum class EFactoryStation : uint8
{
    Surveillance, Oscilloscope, PowerCabinet, Teleoperation
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStationSignal, bool, Value);

// Place the pivot on the floor at the operator side. The local +X axis goes into the cabinet.
UCLASS(Blueprintable,ClassGroup=(Factory))
class PRODUCTIONCONTINUES_API AFactoryStation : public AActor
{
    GENERATED_BODY()
public:
    AFactoryStation();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Station")
    EFactoryStation Kind=EFactoryStation::Oscilloscope;
    // Empty gives an independent unit. Connect any other station's output to this input.
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Station")
    TObjectPtr<AFactoryStation> Source;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Station")
    bool bEnabled=true;

    // Local camera pivots use +X as the viewing direction.
    UPROPERTY(EditAnywhere,Category="Station|Surveillance",meta=(MakeEditWidget,EditCondition="Kind == EFactoryStation::Surveillance",EditConditionHides))
    FTransform CameraOne=FTransform(FRotator(-27,155,0),FVector(15,-110,289));
    UPROPERTY(EditAnywhere,Category="Station|Surveillance",meta=(MakeEditWidget,EditCondition="Kind == EFactoryStation::Surveillance",EditConditionHides))
    FTransform CameraTwo=FTransform(FRotator(-24,-155,0),FVector(15,110,289));

    // Floor points, relative to the console. The service crawler faces its own relay.
    UPROPERTY(EditAnywhere,Category="Station|Teleoperation",meta=(MakeEditWidget,EditCondition="Kind == EFactoryStation::Teleoperation",EditConditionHides))
    FVector Dock=FVector(-50,160,0);
    UPROPERTY(EditAnywhere,Category="Station|Teleoperation",meta=(MakeEditWidget,EditCondition="Kind == EFactoryStation::Teleoperation",EditConditionHides))
    FVector Relay=FVector(-392,160,0);

    // Per-role output: both heads isolated, signal matched, circuit powered or relay restored.
    UPROPERTY(Transient,BlueprintReadOnly,Category="Station")
    bool Output=false;
    UPROPERTY(Transient,BlueprintReadOnly,Category="Station")
    bool Alert=false;
    UPROPERTY(Transient,BlueprintReadOnly,Category="Station")
    bool Driving=false;
    UPROPERTY(BlueprintAssignable,Category="Station")
    FStationSignal OnOutputChanged;
    UPROPERTY(BlueprintAssignable,Category="Station")
    FStationSignal OnAlarmChanged;
    UPROPERTY(BlueprintAssignable,Category="Station")
    FStationSignal OnControlChanged;
    UFUNCTION(BlueprintCallable,Category="Station")
    void ResetStation();
    UFUNCTION(BlueprintCallable,Category="Station")
    void SetEnabled(bool Enabled);
    UFUNCTION(BlueprintCallable,Category="Station")
    void SetSource(AFactoryStation* Input);
    UFUNCTION(BlueprintCallable,Category="Station")
    bool StrikeCamera(AActor* Hit);

    TSharedPtr<FServiceLab> System() const { return Module; }
    void Install(FFactoryGame& Game,FRobot* Pilot);
    void Uninstall();
    void Step(FFactoryGame& Game,FRobot* Pilot,double Dt,bool Allow,bool Concealed);
private:
    bool bRequiresSource=false;
    TSharedPtr<FServiceLab> Module;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Preview;
    UPROPERTY()
    TObjectPtr<class UArrowComponent> Front;
    void Publish(bool Value,bool Alarm,bool Remote);
};
