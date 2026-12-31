#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRPanelDamageComponent.generated.h"

class UPrimitiveComponent;

USTRUCT(BlueprintType)
struct FCRPanelDamageZone
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") FName ZoneId = NAME_None;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage", meta=(ClampMin="0.0", ClampMax="1.0")) float Damage = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage", meta=(ClampMin="1.0")) float FullDamageImpulse = 180000.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCRPanelDamageChanged, FName, ZoneId, float, Damage, FVector, ImpactPoint);

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRPanelDamageComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCRPanelDamageComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage") TArray<FCRPanelDamageZone> Zones;
    UPROPERTY(BlueprintAssignable, Category="Damage") FCRPanelDamageChanged OnPanelDamageChanged;
    UFUNCTION(BlueprintCallable, Category="Damage") float GetZoneDamage(FName ZoneId) const;
    UFUNCTION(BlueprintCallable, Category="Damage") void ResetAllDamage();
protected:
    virtual void BeginPlay() override;
private:
    UFUNCTION() void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
    int32 FindZoneIndex(FName ZoneId) const;
};
