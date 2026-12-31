#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRStructuralDestructionComponent.generated.h"

class UGeometryCollectionComponent;

USTRUCT(BlueprintType)
struct FCRStructuralCollectionBinding
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    FName CollectionId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    TObjectPtr<UGeometryCollectionComponent> Collection = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0.0"))
    float MinimumImpactImpulse = 2500.0f;

    // Converts the reported collision impulse magnitude into Chaos strain units.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0.0"))
    float StrainPerImpulseUnit = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0.0"))
    float MaximumStrainPerImpact = 250000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0.0"))
    float StrainRadiusCm = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0"))
    int32 PropagationDepth = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction", meta=(ClampMin="0.0", ClampMax="1.0"))
    float PropagationFactor = 0.55f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    bool bUseInternalStrain = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    bool bApplyBreakingVelocity = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(
    FCRStructuralStrainApplied,
    UGeometryCollectionComponent*, Collection,
    FName, CollectionId,
    int32, ItemIndex,
    float, Strain,
    FVector, ImpactPoint);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRStructuralDestructionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRStructuralDestructionComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    bool bAutoDiscoverGeometryCollections = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Structural Destruction")
    TArray<FCRStructuralCollectionBinding> Collections;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Structural Destruction")
    FCRStructuralStrainApplied OnStructuralStrainApplied;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Structural Destruction")
    void BindGeometryCollections();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Structural Destruction")
    bool ApplyImpactToCollection(UGeometryCollectionComponent* Collection,
        int32 ItemIndex, FVector WorldImpactPoint, FVector ImpactNormal,
        float ImpactImpulseMagnitude);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Structural Destruction")
    bool ApplyStrainToCollection(UGeometryCollectionComponent* Collection,
        int32 ItemIndex, FVector WorldImpactPoint, float Strain);

    UFUNCTION(BlueprintPure, Category="Crash Reality|Structural Destruction")
    int32 GetBoundCollectionCount() const { return BoundCollections.Num(); }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleGeometryCollectionHit(UPrimitiveComponent* HitComponent,
        AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        FVector NormalImpulse, const FHitResult& Hit);

    FCRStructuralCollectionBinding* FindBinding(
        const UGeometryCollectionComponent* Collection);
    const FCRStructuralCollectionBinding* FindBinding(
        const UGeometryCollectionComponent* Collection) const;
    void UnbindGeometryCollections();

    UPROPERTY(Transient)
    TArray<TObjectPtr<UGeometryCollectionComponent>> BoundCollections;
};
