#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CREnvironmentDestructionComponent.generated.h"

class UNiagaraSystem;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;

UENUM(BlueprintType)
enum class ECREnvironmentPropState : uint8
{
    Intact,
    Damaged,
    Destroyed
};

USTRUCT(BlueprintType)
struct FCREnvironmentFragment
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Fragments")
    TObjectPtr<UPrimitiveComponent> Component = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> OriginalParent = nullptr;

    UPROPERTY(Transient)
    FTransform OriginalRelativeTransform = FTransform::Identity;

    UPROPERTY(Transient)
    FTransform OriginalWorldTransform = FTransform::Identity;
};

USTRUCT(BlueprintType)
struct FCREnvironmentDestructibleTarget
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction")
    FName TargetId = NAME_None;

    // One independently authored prop, barrier section, sign, crate, or other breakable object.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction")
    TObjectPtr<UPrimitiveComponent> MainComponent = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction")
    TArray<FCREnvironmentFragment> Fragments;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction", meta=(ClampMin="1.0"))
    float MaximumHealth = 100.0f;

    // An impact of this impulse magnitude removes approximately all remaining health.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction", meta=(ClampMin="1.0"))
    float ImpulseForFullDamage = 80000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Fragments", meta=(ClampMin="0.0"))
    float FragmentImpulseScale = 0.75f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Fragments", meta=(ClampMin="0.0"))
    float RadialFragmentImpulse = 18000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Fragments", meta=(ClampMin="0.0"))
    float FragmentAngularImpulse = 9000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Fragments", meta=(ClampMin="0.0"))
    float FragmentLifetimeSeconds = 12.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Effects")
    TObjectPtr<UNiagaraSystem> BreakEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Effects")
    TObjectPtr<USoundBase> BreakSound = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Environment|Destruction")
    float CurrentHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Environment|Destruction")
    ECREnvironmentPropState State = ECREnvironmentPropState::Intact;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FCREnvironmentTargetChanged,
    FName, TargetId,
    ECREnvironmentPropState, NewState,
    float, Health,
    FVector, ImpactPoint);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCREnvironmentDestructionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCREnvironmentDestructionComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Environment|Destruction")
    TArray<FCREnvironmentDestructibleTarget> Targets;

    UPROPERTY(BlueprintAssignable, Category="Environment|Destruction")
    FCREnvironmentTargetChanged OnTargetChanged;

    UFUNCTION(BlueprintCallable, Category="Environment|Destruction")
    void BindDestructibleTargets();

    UFUNCTION(BlueprintCallable, Category="Environment|Destruction", meta=(ClampMin="0.0"))
    bool ApplyImpact(FName TargetId, float ImpactImpulseMagnitude,
        FVector WorldImpactPoint, FVector ImpactNormal, FVector ImpactImpulse);

    UFUNCTION(BlueprintCallable, Category="Environment|Destruction")
    bool DestroyTarget(FName TargetId, FVector WorldImpactPoint,
        FVector ImpactNormal, FVector ImpactImpulse);

    UFUNCTION(BlueprintPure, Category="Environment|Destruction")
    float GetTargetHealth(FName TargetId) const;

    UFUNCTION(BlueprintPure, Category="Environment|Destruction")
    ECREnvironmentPropState GetTargetState(FName TargetId) const;

    UFUNCTION(BlueprintCallable, Category="Environment|Destruction")
    bool RepairTarget(FName TargetId);

    UFUNCTION(BlueprintCallable, Category="Environment|Destruction")
    void RepairAllTargets();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleTargetHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    FCREnvironmentDestructibleTarget* FindTargetById(FName TargetId);
    FCREnvironmentDestructibleTarget* FindTargetByComponent(const UPrimitiveComponent* Component);
    const FCREnvironmentDestructibleTarget* FindTargetById(FName TargetId) const;

    void ReleaseTargetFragments(FCREnvironmentDestructibleTarget& Target,
        FVector WorldImpactPoint, FVector ImpactNormal, FVector ImpactImpulse);
    void RestoreTargetFragments(FCREnvironmentDestructibleTarget& Target);
    void CleanupTargetFragments(FName TargetId);
    void ClearCleanupTimer(FName TargetId);

    TMap<FName, FTimerHandle> CleanupTimers;
};
