#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRMechanicalDamageVisualComponent.generated.h"

class UPrimitiveComponent;
class UCRMeshDeformationComponent;

UENUM(BlueprintType)
enum class ECRMechanicalVisualMode : uint8
{
    Dent,
    Bend
};

USTRUCT(BlueprintType)
struct FCRMechanicalDamageZone
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage")
    FName ZoneId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage")
    ECRMechanicalVisualMode VisualMode = ECRMechanicalVisualMode::Dent;

    // Assign a separate deformation component for this wheel, rim, arm or steering link.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage")
    TObjectPtr<UCRMeshDeformationComponent> DeformationTarget = nullptr;

    // Optional collision proxy that reports impacts for this zone.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage")
    TObjectPtr<UPrimitiveComponent> HitProxy = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="1.0"))
    float ImpulseForFullDamage = 100000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="1.0"))
    float MaxInfluenceRadiusCm = 22.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="0.0"))
    float MaxDentDepthCm = 7.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="0.0"))
    float MaxBendDisplacementCm = 16.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Damage01 = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FCRMechanicalZoneDamageEvent,
    FName, ZoneId,
    float, Damage01,
    FVector, WorldImpactPoint,
    FVector, WorldDeformationDirection);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRMechanicalDamageVisualComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRMechanicalDamageVisualComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Mechanical Damage")
    TArray<FCRMechanicalDamageZone> Zones;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Mechanical Damage")
    FCRMechanicalZoneDamageEvent OnMechanicalZoneDamaged;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Mechanical Damage")
    void BindZoneCollisionComponents();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Mechanical Damage", meta=(ClampMin="0.0", ClampMax="1.0"))
    void ApplyMechanicalDamage(FName ZoneId, FVector WorldImpactPoint,
        FVector WorldDeformationDirection, float Damage01);

    UFUNCTION(BlueprintPure, Category="Crash Reality|Mechanical Damage")
    float GetZoneDamage(FName ZoneId) const;

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Mechanical Damage")
    bool RepairZone(FName ZoneId);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Mechanical Damage")
    void RepairAllZones();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleZoneHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    FCRMechanicalDamageZone* FindZoneById(FName ZoneId);
    FCRMechanicalDamageZone* FindZoneByProxy(const UPrimitiveComponent* Component);
    void UnbindZoneCollisionComponents();
};
