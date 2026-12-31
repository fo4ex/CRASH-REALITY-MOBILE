#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRImpactDamageComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FCRImpactDamageEvent,
    UPrimitiveComponent*, HitComponent,
    float, ImpactEnergyJoules,
    float, Damage01,
    const FHitResult&, Hit);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRImpactDamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRImpactDamageComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Damage", meta=(ClampMin="1.0"))
    float EnergyForFullDamageJoules = 45000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Damage", meta=(ClampMin="0.0"))
    float MinimumImpactSpeedCmPerSecond = 250.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Damage", meta=(ClampMin="0.0", ClampMax="1.0"))
    float DamageRetentionPerHit = 0.82f;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Damage")
    FCRImpactDamageEvent OnImpactDamage;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Damage")
    void BindCollisionComponents();

    UFUNCTION(BlueprintPure, Category="Crash Reality|Damage")
    float GetAccumulatedDamage01() const { return AccumulatedDamage01; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPrimitiveComponent>> BoundComponents;

    UPROPERTY(VisibleInstanceOnly, Category="Crash Reality|Damage")
    float AccumulatedDamage01 = 0.0f;

    UFUNCTION()
    void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
};