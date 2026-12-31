#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRPanelDamageComponent.generated.h"

UENUM(BlueprintType)
enum class ECRVehiclePanel : uint8
{
    FrontBumper,
    RearBumper,
    Hood,
    Trunk,
    LeftFrontDoor,
    RightFrontDoor,
    LeftRearDoor,
    RightRearDoor,
    LeftFrontFender,
    RightFrontFender,
    LeftRearQuarter,
    RightRearQuarter,
    Roof,
    Windshield
};

USTRUCT(BlueprintType)
struct FCRPanelDamage
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    ECRVehiclePanel Panel = ECRVehiclePanel::FrontBumper;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(ClampMin="0.0", ClampMax="1.0"))
    float Damage = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCRPanelDamageChanged, ECRVehiclePanel, Panel, float, NewDamage);

/**
 * Tracks independent normalized damage values for named vehicle body panels.
 * Visual deformation must be implemented by a mesh-specific Blueprint or solver.
 */
UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRPanelDamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCRPanelDamageComponent();

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Damage")
    void ApplyPanelDamage(ECRVehiclePanel Panel, float DamageAmount);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Damage")
    void RepairPanel(ECRVehiclePanel Panel);

    UFUNCTION(BlueprintCallable, Category="Crash Reality|Damage")
    void RepairAllPanels();

    UFUNCTION(BlueprintPure, Category="Crash Reality|Damage")
    float GetPanelDamage(ECRVehiclePanel Panel) const;

    UPROPERTY(BlueprintAssignable, Category="Crash Reality|Damage")
    FCRPanelDamageChanged OnPanelDamageChanged;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Damage")
    TArray<FCRPanelDamage> Panels;

private:
    int32 FindPanelIndex(ECRVehiclePanel Panel) const;
};
