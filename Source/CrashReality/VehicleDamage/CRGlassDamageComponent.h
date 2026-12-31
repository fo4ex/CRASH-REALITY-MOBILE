#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CRGlassDamageComponent.generated.h"

class UNiagaraSystem;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;

UENUM(BlueprintType)
enum class ECRGlassState : uint8
{
    Intact,
    Cracked,
    Shattered
};

USTRUCT(BlueprintType)
struct FCRGlassShardPart
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Shards")
    TObjectPtr<UPrimitiveComponent> ShardComponent = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> OriginalAttachParent = nullptr;

    UPROPERTY(Transient)
    FTransform OriginalRelativeTransform = FTransform::Identity;

    UPROPERTY(Transient)
    FTransform OriginalWorldTransform = FTransform::Identity;
};

USTRUCT(BlueprintType)
struct FCRGlassPanel
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass")
    FName GlassId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass")
    TObjectPtr<UPrimitiveComponent> GlassComponent = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass")
    TArray<FCRGlassShardPart> Shards;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass", meta=(ClampMin="0.0"))
    float CrackImpulseThreshold = 18000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass", meta=(ClampMin="0.0"))
    float ShatterImpulseThreshold = 65000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Shards", meta=(ClampMin="0.0"))
    float ShardImpulseScale = 0.65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Shards", meta=(ClampMin="0.0"))
    float RadialShardImpulse = 2200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Shards", meta=(ClampMin="0.0"))
    float ShardAngularImpulse = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Shards", meta=(ClampMin="0.0"))
    float ShardLifetimeSeconds = 8.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Effects")
    TObjectPtr<UNiagaraSystem> ShatterEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass|Effects")
    TObjectPtr<USoundBase> ShatterSound = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Glass")
    ECRGlassState State = ECRGlassState::Intact;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FCRGlassStateChanged, FName, GlassId, ECRGlassState, State);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FCRGlassShatteredEvent,
    FName, GlassId,
    FVector, ImpactPoint,
    FVector, ImpactImpulse,
    int32, ReleasedShardCount);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRGlassDamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRGlassDamageComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass")
    TArray<FCRGlassPanel> GlassPanels;

    UPROPERTY(BlueprintAssignable, Category="Glass")
    FCRGlassStateChanged OnGlassStateChanged;

    UPROPERTY(BlueprintAssignable, Category="Glass|Shards")
    FCRGlassShatteredEvent OnGlassShattered;

    UFUNCTION(BlueprintCallable, Category="Glass")
    bool SetGlassState(FName GlassId, ECRGlassState NewState);

    UFUNCTION(BlueprintCallable, Category="Glass|Shards")
    bool ShatterGlass(FName GlassId, FVector WorldImpactPoint,
        FVector ImpactImpulse, FVector ImpactNormal);

    UFUNCTION(BlueprintCallable, Category="Glass")
    bool RepairGlass(FName GlassId);

    UFUNCTION(BlueprintCallable, Category="Glass")
    void RepairAllGlass();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    bool ShatterPanel(FCRGlassPanel& Panel, FVector WorldImpactPoint,
        FVector ImpactImpulse, FVector ImpactNormal);

    void RestorePanelShards(FCRGlassPanel& Panel);
    void DeactivateShard(UPrimitiveComponent* Shard);
    void ClearShardCleanupTimers();

    TMap<TWeakObjectPtr<UPrimitiveComponent>, FTimerHandle> ShardCleanupTimers;
};
