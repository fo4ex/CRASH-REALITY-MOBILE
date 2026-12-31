#include "CRVehicleControlComponent.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "CRVehicleHandlingDamageComponent.h"

UCRVehicleControlComponent::UCRVehicleControlComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRVehicleControlComponent::BeginPlay()
{
    Super::BeginPlay();

    AActor* Owner = GetOwner();
    if (Owner && !VehicleMovement)
    {
        VehicleMovement = Owner->FindComponentByClass<UChaosWheeledVehicleMovementComponent>();
    }

    if (Owner && !HandlingDamage)
    {
        HandlingDamage = Owner->FindComponentByClass<UCRVehicleHandlingDamageComponent>();
    }
}

float UCRVehicleControlComponent::NormalizeAxis(float Value, float DeadZone) const
{
    const float Clamped = FMath::Clamp(Value, -1.0f, 1.0f);
    return FMath::Abs(Clamped) < DeadZone ? 0.0f : Clamped;
}

void UCRVehicleControlComponent::SetDriveInput(float Value)
{
    if (!VehicleMovement)
    {
        return;
    }

    float EffectiveThrottle = FMath::Clamp(Value, 0.0f, 1.0f);
    if (bApplyHandlingDamageToInputs && HandlingDamage)
    {
        const float TireHealth = HandlingDamage->GetAverageTireHealth01();
        const float DamageScale = FMath::Lerp(
            1.0f, TireHealth, FMath::Clamp(TireDamageThrottleInfluence, 0.0f, 1.0f));
        EffectiveThrottle *= DamageScale;
    }

    VehicleMovement->SetThrottleInput(EffectiveThrottle);
}

void UCRVehicleControlComponent::SetBrakeInput(float Value)
{
    if (VehicleMovement)
    {
        VehicleMovement->SetBrakeInput(FMath::Clamp(Value, 0.0f, 1.0f));
    }
}

void UCRVehicleControlComponent::SetSteeringInput(float Value)
{
    if (!VehicleMovement)
    {
        return;
    }

    float EffectiveSteering = FMath::Clamp(Value, -1.0f, 1.0f);
    if (bApplyHandlingDamageToInputs && HandlingDamage)
    {
        const float SteeringHealth = HandlingDamage->GetAverageSteeringHealth01();
        const float SuspensionHealth = HandlingDamage->GetAverageSuspensionHealth01();

        const float SteeringScale = FMath::Lerp(
            1.0f, SteeringHealth, FMath::Clamp(SteeringDamageInfluence, 0.0f, 1.0f));
        const float SuspensionScale = FMath::Lerp(
            1.0f, SuspensionHealth,
            FMath::Clamp(SuspensionDamageSteeringInfluence, 0.0f, 1.0f));

        EffectiveSteering *= SteeringScale * SuspensionScale;
    }

    VehicleMovement->SetSteeringInput(NormalizeAxis(EffectiveSteering, SteeringDeadZone));
}

void UCRVehicleControlComponent::SetHandbrakeInput(float Value)
{
    if (VehicleMovement)
    {
        VehicleMovement->SetHandbrakeInput(FMath::Clamp(Value, 0.0f, 1.0f));
    }
}

void UCRVehicleControlComponent::SetGear(int32 Gear, bool bImmediate)
{
    if (VehicleMovement)
    {
        VehicleMovement->SetTargetGear(Gear, bImmediate);
    }
}
