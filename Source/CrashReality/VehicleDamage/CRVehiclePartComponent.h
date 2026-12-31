#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRVehiclePartComponent.generated.h"

class UPhysicsConstraintComponent;
class UPrimitiveComponent;
class USceneComponent;

UENUM(BlueprintType)
enum class ECRVehiclePartState : uint8
{
    Attached,
    Detached,
    Broken
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FCRVehiclePartStateChanged, FName, PartId, ECRVehiclePartState, NewState);

USTRUCT(BlueprintType)
struct FCRVehiclePartSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part")
    FName PartId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part")
    TObjectPtr<UPrimitiveComponent> PartComponent = nullptr;

    // Rigid body that the part is constrained to. Defaults to the original attach parent/root.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part")
    TObjectPtr<UPrimitiveComponent> ParentBody = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="0.0"))
    float DetachImpulseThreshold = 95000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="0.0"))
    float BreakImpulseThreshold = 180000.0f;

    // Constraint break thresholds are force (linear) and torque (angular), not hit impulse.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="1.0"))
    float ConstraintLinearBreakThreshold = 160000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="1.0"))
    float ConstraintAngularBreakThreshold = 450000.0f;

    // Fixed joint is the default. Enable for door-like parts that need one rotational axis.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part")
    bool bUseHingeConstraint = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Part", meta=(ClampMin="0.0", ClampMax="180.0"))
    float HingeLimitDegrees = 45.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Part")
    ECRVehiclePartState State = ECRVehiclePartState::Attached;

    UPROPERTY(Transient)
    TObjectPtr<UPhysicsConstraintComponent> RuntimeConstraint = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> OriginalAttachParent = nullptr;

    UPROPERTY(Transient)
    FTransform OriginalRelativeTransform = FTransform::Identity;
};

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRVehiclePartComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRVehiclePartComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Parts")
    TArray<FCRVehiclePartSlot> Parts;

    UPROPERTY(BlueprintAssignable, Category="Vehicle Parts")
    FCRVehiclePartStateChanged OnPartStateChanged;

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    bool DetachPart(FName PartId, FVector Impulse);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    bool BreakPart(FName PartId);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    bool RepairPart(FName PartId);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    void RepairAllParts();

    UFUNCTION(BlueprintPure, Category="Vehicle Parts")
    ECRVehiclePartState GetPartState(FName PartId) const;

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    int32 FindPartIndex(FName PartId) const;
    bool CreateConstraintForPart(FCRVehiclePartSlot& Slot);
    void ReleaseConstraint(FCRVehiclePartSlot& Slot);
    void HandleConstraintBreak(FCRVehiclePartSlot& Slot);
};
