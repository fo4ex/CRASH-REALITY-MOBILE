#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRVehicleControlComponent.generated.h"

class UChaosWheeledVehicleMovementComponent;
class UCRVehicleHandlingDamageComponent;

/**
 * Blueprint-facing input adapter for Chaos vehicles.
 * Optional handling-damage modifiers reduce drive and steering inputs as components fail.
 */
UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRVehicleControlComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRVehicleControlComponent();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Vehicle Control")
    void SetDriveInput(float Value);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Vehicle Control")
    void SetBrakeInput(float Value);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Vehicle Control")
    void SetSteeringInput(float Value);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Vehicle Control")
    void SetHandbrakeInput(float Value);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Vehicle Control")
    void SetGear(int32 Gear, bool bImmediate = false);

    UFUNCTION(BlueprintPure, Category="Crash Reality|Vehicle Control")
    bool IsVehicleMovementReady() const { return VehicleMovement != nullptr; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Crash Reality|Vehicle Control")
    TObjectPtr<UChaosWheeledVehicleMovementComponent> VehicleMovement;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Crash Reality|Vehicle Control")
    TObjectPtr<UCRVehicleHandlingDamageComponent> HandlingDamage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Vehicle Control")
    bool bApplyHandlingDamageToInputs = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Vehicle Control",
        meta=(ClampMin="0.0", ClampMax="1.0"))
    float TireDamageThrottleInfluence = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Vehicle Control",
        meta=(ClampMin="0.0", ClampMax="1.0"))
    float SteeringDamageInfluence = 0.75f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Vehicle Control",
        meta=(ClampMin="0.0", ClampMax="1.0"))
    float SuspensionDamageSteeringInfluence = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Crash Reality|Vehicle Control",
        meta=(ClampMin="0.0", ClampMax="0.25"))
    float SteeringDeadZone = 0.025f;

private:
    float NormalizeAxis(float Value, float DeadZone) const;
};
