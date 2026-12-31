#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRPowertrainModelComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCRPowertrainTelemetry, float, EngineRPM, int32, Gear, float, OutputTorqueNm);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRPowertrainModelComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRPowertrainModelComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain", meta=(ClampMin="500.0"))
    float IdleRPM = 850.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain", meta=(ClampMin="1000.0"))
    float RedlineRPM = 6500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain", meta=(ClampMin="1.0"))
    float PeakTorqueNm = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain")
    TArray<float> ForwardGearRatios = {3.60f, 2.19f, 1.41f, 1.00f, 0.83f, 0.68f};

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain", meta=(ClampMin="1.0"))
    float FinalDriveRatio = 3.42f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Powertrain", meta=(ClampMin="0.5", ClampMax="1.0"))
    float DrivetrainEfficiency = 0.88f;

    UPROPERTY(BlueprintAssignable, Category="Powertrain")
    FCRPowertrainTelemetry OnTelemetry;

    UFUNCTION(BlueprintCallable, Category="Powertrain")
    void SetThrottle(float Value);

    UFUNCTION(BlueprintCallable, Category="Powertrain")
    void SetClutch(float Value);

    UFUNCTION(BlueprintCallable, Category="Powertrain")
    void ShiftUp();

    UFUNCTION(BlueprintCallable, Category="Powertrain")
    void ShiftDown();

    UFUNCTION(BlueprintPure, Category="Powertrain")
    float GetEngineRPM() const { return EngineRPM; }

    UFUNCTION(BlueprintPure, Category="Powertrain")
    float GetOutputTorqueNm() const { return OutputTorqueNm; }

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    float Throttle = 0.0f;
    float ClutchEngagement = 1.0f;
    float EngineRPM = 850.0f;
    float OutputTorqueNm = 0.0f;
    int32 CurrentGear = 1;

    float EvaluateEngineTorque(float RPM) const;
    void UpdatePowertrain(float DeltaTime);
};