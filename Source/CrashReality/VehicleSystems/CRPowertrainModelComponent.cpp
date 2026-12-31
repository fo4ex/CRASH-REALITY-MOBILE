#include "CRPowertrainModelComponent.h"

UCRPowertrainModelComponent::UCRPowertrainModelComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UCRPowertrainModelComponent::BeginPlay()
{
    Super::BeginPlay();
    EngineRPM = IdleRPM;
}

void UCRPowertrainModelComponent::SetThrottle(float Value)
{
    Throttle = FMath::Clamp(Value, 0.0f, 1.0f);
}

void UCRPowertrainModelComponent::SetClutch(float Value)
{
    ClutchEngagement = FMath::Clamp(Value, 0.0f, 1.0f);
}

void UCRPowertrainModelComponent::ShiftUp()
{
    if (CurrentGear < ForwardGearRatios.Num()) ++CurrentGear;
}

void UCRPowertrainModelComponent::ShiftDown()
{
    if (CurrentGear > 0) --CurrentGear;
}

float UCRPowertrainModelComponent::EvaluateEngineTorque(float RPM) const
{
    const float NormalizedRPM = FMath::Clamp((RPM - IdleRPM) / FMath::Max(1.0f, RedlineRPM - IdleRPM), 0.0f, 1.0f);
    const float LowEnd = FMath::Lerp(0.68f, 1.0f, FMath::Clamp(NormalizedRPM / 0.35f, 0.0f, 1.0f));
    const float HighEnd = FMath::Lerp(1.0f, 0.72f, FMath::Clamp((NormalizedRPM - 0.62f) / 0.38f, 0.0f, 1.0f));
    return PeakTorqueNm * FMath::Min(LowEnd, HighEnd) * Throttle;
}

void UCRPowertrainModelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    UpdatePowertrain(DeltaTime);
}

void UCRPowertrainModelComponent::UpdatePowertrain(float DeltaTime)
{
    if (DeltaTime <= 0.0f || ForwardGearRatios.IsEmpty()) return;

    const float TargetRPM = IdleRPM + Throttle * (RedlineRPM - IdleRPM);
    const float Response = 1.0f - FMath::Exp(-DeltaTime * (Throttle > 0.01f ? 3.5f : 5.0f));
    EngineRPM = FMath::Clamp(FMath::Lerp(EngineRPM, TargetRPM, Response), IdleRPM, RedlineRPM);

    const float EngineTorque = EvaluateEngineTorque(EngineRPM);
    const float GearRatio = CurrentGear == 0 ? 0.0f : ForwardGearRatios[FMath::Clamp(CurrentGear - 1, 0, ForwardGearRatios.Num() - 1)];
    OutputTorqueNm = EngineTorque * GearRatio * FinalDriveRatio * DrivetrainEfficiency * ClutchEngagement;
    OnTelemetry.Broadcast(EngineRPM, CurrentGear, OutputTorqueNm);
}