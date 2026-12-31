#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRImpactEffectsComponent.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class UPrimitiveComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FCRImpactFeedbackEvent,
    UPrimitiveComponent*, HitComponent,
    float, ImpulseMagnitude,
    FVector, ImpactPoint,
    FVector, ImpactNormal);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRImpactEffectsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRImpactEffectsComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX", meta=(ClampMin="0.0"))
    float MinimumEffectImpulse = 3500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX", meta=(ClampMin="0.0"))
    float SparkImpulseThreshold = 12000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX", meta=(ClampMin="0.0"))
    float HeavyImpactImpulseThreshold = 45000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX", meta=(ClampMin="0.0"))
    float PerComponentImpactCooldown = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX")
    TArray<TObjectPtr<UPrimitiveComponent>> ImpactSources;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX")
    TObjectPtr<UNiagaraSystem> DustEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX")
    TObjectPtr<UNiagaraSystem> SparkEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX")
    TObjectPtr<UNiagaraSystem> HeavySmokeEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX")
    TObjectPtr<USoundBase> ImpactSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact FX", meta=(ClampMin="0.0"))
    float ImpactSoundBaseVolume = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact Decals")
    TObjectPtr<UMaterialInterface> ImpactDecalMaterial = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact Decals")
    FVector ImpactDecalSize = FVector(5.0f, 24.0f, 24.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Impact Decals", meta=(ClampMin="0.0"))
    float ImpactDecalLifetime = 18.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Tire Marks")
    TObjectPtr<UMaterialInterface> TireMarkMaterial = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Tire Marks", meta=(ClampMin="1.0"))
    float TireMarkWidthCm = 12.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Tire Marks", meta=(ClampMin="0.1"))
    float TireMarkSegmentMinDistanceCm = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Tire Marks", meta=(ClampMin="0.0"))
    float TireMarkLifetimeSeconds = 45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Environment", meta=(ClampMin="0.0"))
    bool bEnableEnvironmentImpulse = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Environment", meta=(ClampMin="0.0"))
    float EnvironmentImpulseThreshold = 55000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Environment", meta=(ClampMin="0.0"))
    float EnvironmentImpulseRadiusCm = 260.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Environment", meta=(ClampMin="0.0"))
    float EnvironmentRadialImpulseStrength = 180000.0f;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Impact FX")
    FCRImpactFeedbackEvent OnImpactFeedback;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Impact FX")
    void BindImpactSources();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Tire Marks")
    bool AddTireMarkPoint(FName WheelId, FVector WorldPosition,
        FVector SurfaceNormal, float WidthCm = 0.0f);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Tire Marks")
    void ClearTireTrack(FName WheelId);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Tire Marks")
    void ClearAllTireTracks();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    void SpawnImpactFeedback(UPrimitiveComponent* HitComponent,
        float ImpulseMagnitude, const FHitResult& Hit);

    void ApplyEnvironmentImpulse(FVector Origin, float Radius, float Strength);

    UPROPERTY(Transient)
    TArray<TObjectPtr<UPrimitiveComponent>> BoundImpactSources;

    TMap<TWeakObjectPtr<UPrimitiveComponent>, float> LastImpactTimes;
    TMap<FName, FVector> TireTrackLastPoints;
};
