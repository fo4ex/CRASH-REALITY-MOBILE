#include "CRVehicleControlComponent.h"

#include "ChaosWheeledVehicleMovementComponent.h"

UCRVehicleControlComponent::UCRVehicleControlComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRVehicleControlComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!VehicleMovement)
    {
        VehicleMovement = GetOwner()
            ? GetOwner()->FindComponentByClass<UChaosWheeledVehicleMovementComponent>()
            : nullptr;
    }
}

float UCRVehicleControlComponent::NormalizeAxis(float Value, float DeadZone) const
{
    const float Clamped = FMath::Clamp(Value, -1.0f, 1.0f);
    return FMath::Abs(Clamped) < DeadZone ? 0.0f : Clamped;
}

void UCRVehicleControlComponent::SetDriveInput(float Value)
{
    if (VehicleMovement)
    {
        VehicleMovement->SetThrottleInput(FMath::Clamp(Value, 0.0f, 1.0f));
    }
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
    if (VehicleMovement)
    {
        VehicleMovement->SetSteeringInput(NormalizeAxis(Value, SteeringDeadZone));
    }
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
