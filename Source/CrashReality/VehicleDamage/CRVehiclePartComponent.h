#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRVehiclePartComponent.generated.h"

class UPrimitiveComponent;

UENUM(BlueprintType)
enum class ECRVehiclePartState : uint8
{
    Attached,
    Detached,
    Broken
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCRVehiclePartStateChanged, FName, PartId, ECRVehiclePartState, NewState);

USTRUCT(BlueprintType)
struct FCRVehiclePartSlot
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part") FName PartId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part") TObjectPtr<UPrimitiveComponent> PartComponent = nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="0.0")) float DetachImpulseThreshold = 95000.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="0.0")) float BreakImpulseThreshold = 180000.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Part") ECRVehiclePartState State = ECRVehiclePartState::Attached;
};

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRVehiclePartComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCRVehiclePartComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Parts") TArray<FCRVehiclePartSlot> Parts;
    UPROPERTY(BlueprintAssignable, Category="Vehicle Parts") FCRVehiclePartStateChanged OnPartStateChanged;
    UFUNCTION(BlueprintCallable, Category="Vehicle Parts") bool DetachPart(FName PartId, FVector Impulse);
    UFUNCTION(BlueprintCallable, Category="Vehicle Parts") bool BreakPart(FName PartId);
    UFUNCTION(BlueprintCallable, Category="Vehicle Parts") bool RepairPart(FName PartId);
    UFUNCTION(BlueprintCallable, Category="Vehicle Parts") void RepairAllParts();
protected:
    virtual void BeginPlay() override;
private:
    UFUNCTION() void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
    int32 FindPartIndex(FName PartId) const;
};
