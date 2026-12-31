#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRVehicleHandlingDamageComponent.generated.h"

class UPrimitiveComponent;

USTRUCT(BlueprintType)
struct FCRVehicleCornerDamageSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    FName CornerId = NAME_None;

    // Enable on the front axle corners so steering health is averaged from those wheels only.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    bool bSteeringAxle = false;

    // Assign the wheel's collision primitive for this corner in the vehicle Blueprint.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Handling")
    TObjectPtr<UPrimitiveComponent> WheelCollision = nullptr;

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
};
