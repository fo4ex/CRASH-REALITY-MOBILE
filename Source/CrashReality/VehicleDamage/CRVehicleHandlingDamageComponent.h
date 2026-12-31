#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRVehicleHandlingDamageComponent.generated.h"

class UChaosWheeledVehicleMovementComponent;
class UPrimitiveComponent;

USTRUCT(BlueprintType)
struct FCRVehicleCornerDamageSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    FName CornerId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    bool bSteeringAxle = false;

    // Chaos wheel index is the index in the vehicle's Wheel Setups array.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="-1"))
    int32 ChaosWheelIndex = INDEX_NONE;

    // Optional collision primitive for impact-event binding.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    TObjectPtr<UPrimitiveComponent> WheelCollision = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseFrictionMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseMaxSteerAngleDegrees = 0.0f;

    // Enable only after copying the matching wheel's suspension values from its Chaos wheel setup.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    bool bApplySuspensionDamageToChaos = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseSuspensionRate = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseSuspensionDamping = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    float BaseSuspensionPreload = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseSuspensionMaxRaise = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float BaseSuspensionMaxDrop = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Handling")
    float TireHealth01 = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Handling")
    float SuspensionHealth01 = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Handling")
    float SteeringHealth01 = 1.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(
    FCRVehicleCornerDamageEvent,
    FName, CornerId,
    float, TireDamage01,
    float, SuspensionDamage01,
    float, SteeringDamage01,
    float, ImpactEnergyJoules);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRVehicleHandlingDamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRVehicleHandlingDamageComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="1.0"))
    float EnergyForFullTireDamageJoules = 18000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="1.0"))
    float EnergyForFullSuspensionDamageJoules = 42000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="1.0"))
    float EnergyForFullSteeringDamageJoules = 55000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    float MinimumImpactSpeedCmPerSecond = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MinimumTireFrictionScale = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MinimumSuspensionSpringScale = 0.20f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MinimumSuspensionDampingScale = 0.10f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MinimumSteeringAngleScale = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    TObjectPtr<UChaosWheeledVehicleMovementComponent> VehicleMovement = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    TArray<FCRVehicleCornerDamageSlot> Corners;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Handling")
    FCRVehicleCornerDamageEvent OnCornerDamage;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Handling")
    void BindWheelCollisionComponents();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Handling", meta=(ClampMin="0.0"))
    void ApplyImpactToCorner(FName CornerId, float ImpactEnergyJoules);

    UFUNCTION(BlueprintPure, Category="Crash Reality|Handling")
    bool GetCornerDamage(FName CornerId, float& TireDamage01,
        float& SuspensionDamage01, float& SteeringDamage01) const;

    UFUNCTION(BlueprintPure, Category="Crash Reality|Handling")
    float GetAverageTireHealth01() const;

    UFUNCTION(BlueprintPure, Category="Crash Reality|Handling")
    float GetAverageSuspensionHealth01() const;

    UFUNCTION(BlueprintPure, Category="Crash Reality|Handling")
    float GetAverageSteeringHealth01() const;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Handling")
    bool ResetCorner(FName CornerId);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Handling")
    void ResetAllCorners();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleWheelHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    FCRVehicleCornerDamageSlot* FindCornerByComponent(const UPrimitiveComponent* Component);
    FCRVehicleCornerDamageSlot* FindCornerById(FName CornerId);
    const FCRVehicleCornerDamageSlot* FindCornerById(FName CornerId) const;
    void UnbindWheelCollisionComponents();
    void ApplyCornerDamageToChaos(FCRVehicleCornerDamageSlot& Corner);
};
