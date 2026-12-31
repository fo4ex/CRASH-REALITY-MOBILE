#include "CRVehicleHandlingDamageComponent.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UCRVehicleHandlingDamageComponent::UCRVehicleHandlingDamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRVehicleHandlingDamageComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!VehicleMovement && GetOwner())
    {
        VehicleMovement = GetOwner()->FindComponentByClass<UChaosWheeledVehicleMovementComponent>();
    }

    BindWheelCollisionComponents();

    // Apply the configured baseline/damage state once the Chaos vehicle has initialized.
    for (FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        ApplyCornerDamageToChaos(Corner);
    }
}

void UCRVehicleHandlingDamageComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    UnbindWheelCollisionComponents();
    Super::EndPlay(EndPlayReason);
}

void UCRVehicleHandlingDamageComponent::BindWheelCollisionComponents()
{
    for (FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        UPrimitiveComponent* WheelComponent = Corner.WheelCollision.Get();
        if (!IsValid(WheelComponent))
        {
            continue;
        }

        WheelComponent->OnComponentHit.AddUniqueDynamic(
            this, &UCRVehicleHandlingDamageComponent::HandleWheelHit);
    }
}

void UCRVehicleHandlingDamageComponent::UnbindWheelCollisionComponents()
{
    for (FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        if (UPrimitiveComponent* WheelComponent = Corner.WheelCollision.Get())
        {
            WheelComponent->OnComponentHit.RemoveDynamic(
                this, &UCRVehicleHandlingDamageComponent::HandleWheelHit);
        }
    }
}

FCRVehicleCornerDamageSlot* UCRVehicleHandlingDamageComponent::FindCornerByComponent(
    const UPrimitiveComponent* Component)
{
    if (!Component)
    {
        return nullptr;
    }

    return Corners.FindByPredicate(
        [Component](const FCRVehicleCornerDamageSlot& Corner)
        {
            return Corner.WheelCollision.Get() == Component;
        });
}

FCRVehicleCornerDamageSlot* UCRVehicleHandlingDamageComponent::FindCornerById(FName CornerId)
{
    return Corners.FindByPredicate(
        [CornerId](const FCRVehicleCornerDamageSlot& Corner)
        {
            return Corner.CornerId == CornerId;
        });
}

const FCRVehicleCornerDamageSlot* UCRVehicleHandlingDamageComponent::FindCornerById(
    FName CornerId) const
{
    return Corners.FindByPredicate(
        [CornerId](const FCRVehicleCornerDamageSlot& Corner)
        {
            return Corner.CornerId == CornerId;
        });
}

void UCRVehicleHandlingDamageComponent::HandleWheelHit(
    UPrimitiveComponent* HitComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    FVector NormalImpulse,
    const FHitResult& Hit)
{
    if (!IsValid(HitComponent) || OtherActor == GetOwner())
    {
        return;
    }

    const FCRVehicleCornerDamageSlot* Corner = FindCornerByComponent(HitComponent);
    if (!Corner || Corner->CornerId.IsNone())
    {
        return;
    }

    const FVector WheelVelocity =
        HitComponent->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint);
    const FVector OtherVelocity = IsValid(OtherComponent)
        ? OtherComponent->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint)
        : FVector::ZeroVector;

    const float RelativeSpeedCmPerSecond = (WheelVelocity - OtherVelocity).Size();
    if (RelativeSpeedCmPerSecond < MinimumImpactSpeedCmPerSecond)
    {
        return;
    }

    const float MassKg = FMath::Max(1.0f, HitComponent->GetMass());
    const float SpeedMetersPerSecond = RelativeSpeedCmPerSecond * 0.01f;
    const float ImpactEnergyJoules =
        0.5f * MassKg * FMath::Square(SpeedMetersPerSecond);

    ApplyImpactToCorner(Corner->CornerId, ImpactEnergyJoules);
}

void UCRVehicleHandlingDamageComponent::ApplyImpactToCorner(
    FName CornerId, float ImpactEnergyJoules)
{
    FCRVehicleCornerDamageSlot* Corner = FindCornerById(CornerId);
    if (!Corner || ImpactEnergyJoules <= 0.0f)
    {
        return;
    }

    const float TireDamage = FMath::Clamp(
        ImpactEnergyJoules / FMath::Max(1.0f, EnergyForFullTireDamageJoules),
        0.0f, 1.0f);
    const float SuspensionDamage = FMath::Clamp(
        ImpactEnergyJoules / FMath::Max(1.0f, EnergyForFullSuspensionDamageJoules),
        0.0f, 1.0f);
    const float SteeringDamage = FMath::Clamp(
        ImpactEnergyJoules / FMath::Max(1.0f, EnergyForFullSteeringDamageJoules),
        0.0f, 1.0f);

    Corner->TireHealth01 = FMath::Clamp(
        Corner->TireHealth01 * (1.0f - TireDamage), 0.0f, 1.0f);
    Corner->SuspensionHealth01 = FMath::Clamp(
        Corner->SuspensionHealth01 * (1.0f - SuspensionDamage), 0.0f, 1.0f);
    Corner->SteeringHealth01 = FMath::Clamp(
        Corner->SteeringHealth01 * (1.0f - SteeringDamage), 0.0f, 1.0f);

    ApplyCornerDamageToChaos(*Corner);

    OnCornerDamage.Broadcast(
        CornerId,
        1.0f - Corner->TireHealth01,
        1.0f - Corner->SuspensionHealth01,
        1.0f - Corner->SteeringHealth01,
        ImpactEnergyJoules);
}

void UCRVehicleHandlingDamageComponent::ApplyCornerDamageToChaos(
    FCRVehicleCornerDamageSlot& Corner)
{
    if (!VehicleMovement || Corner.ChaosWheelIndex < 0
        || Corner.ChaosWheelIndex >= VehicleMovement->GetNumWheels())
    {
        return;
    }

    const int32 WheelIndex = Corner.ChaosWheelIndex;
    const float TireHealth = FMath::Clamp(Corner.TireHealth01, 0.0f, 1.0f);
    const float SuspensionHealth = FMath::Clamp(Corner.SuspensionHealth01, 0.0f, 1.0f);
    const float SteeringHealth = FMath::Clamp(Corner.SteeringHealth01, 0.0f, 1.0f);

    // This is the actual per-wheel Chaos friction limit, not only an input-side throttle penalty.
    const float FrictionScale = FMath::Lerp(
        FMath::Clamp(MinimumTireFrictionScale, 0.0f, 1.0f), 1.0f, TireHealth);
    VehicleMovement->SetWheelFrictionMultiplier(
        WheelIndex, FMath::Max(0.0f, Corner.BaseFrictionMultiplier) * FrictionScale);

    if (Corner.bSteeringAxle && Corner.BaseMaxSteerAngleDegrees > 0.0f)
    {
        const float SteeringScale = FMath::Lerp(
            FMath::Clamp(MinimumSteeringAngleScale, 0.0f, 1.0f), 1.0f, SteeringHealth);
        VehicleMovement->SetWheelMaxSteerAngle(
            WheelIndex, Corner.BaseMaxSteerAngleDegrees * SteeringScale);
    }

    if (Corner.bApplySuspensionDamageToChaos && Corner.BaseSuspensionRate > 0.0f)
    {
        const float SpringScale = FMath::Lerp(
            FMath::Clamp(MinimumSuspensionSpringScale, 0.0f, 1.0f), 1.0f, SuspensionHealth);
        const float DampingScale = FMath::Lerp(
            FMath::Clamp(MinimumSuspensionDampingScale, 0.0f, 1.0f), 1.0f, SuspensionHealth);

        VehicleMovement->SetSuspensionParams(
            Corner.BaseSuspensionRate * SpringScale,
            Corner.BaseSuspensionDamping * DampingScale,
            Corner.BaseSuspensionPreload * SuspensionHealth,
            Corner.BaseSuspensionMaxRaise,
            Corner.BaseSuspensionMaxDrop,
            WheelIndex);
    }
}

bool UCRVehicleHandlingDamageComponent::GetCornerDamage(
    FName CornerId,
    float& TireDamage01,
    float& SuspensionDamage01,
    float& SteeringDamage01) const
{
    const FCRVehicleCornerDamageSlot* Corner = FindCornerById(CornerId);
    if (!Corner)
    {
        TireDamage01 = 0.0f;
        SuspensionDamage01 = 0.0f;
        SteeringDamage01 = 0.0f;
        return false;
    }

    TireDamage01 = 1.0f - Corner->TireHealth01;
    SuspensionDamage01 = 1.0f - Corner->SuspensionHealth01;
    SteeringDamage01 = 1.0f - Corner->SteeringHealth01;
    return true;
}

float UCRVehicleHandlingDamageComponent::GetAverageTireHealth01() const
{
    float TotalHealth = 0.0f;
    int32 Count = 0;
    for (const FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        if (Corner.CornerId.IsNone())
        {
            continue;
        }

        TotalHealth += FMath::Clamp(Corner.TireHealth01, 0.0f, 1.0f);
        ++Count;
    }

    return Count > 0 ? TotalHealth / static_cast<float>(Count) : 1.0f;
}

float UCRVehicleHandlingDamageComponent::GetAverageSuspensionHealth01() const
{
    float TotalHealth = 0.0f;
    int32 Count = 0;
    for (const FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        if (!Corner.bSteeringAxle || Corner.CornerId.IsNone())
        {
            continue;
        }

        TotalHealth += FMath::Clamp(Corner.SuspensionHealth01, 0.0f, 1.0f);
        ++Count;
    }

    return Count > 0 ? TotalHealth / static_cast<float>(Count) : 1.0f;
}

float UCRVehicleHandlingDamageComponent::GetAverageSteeringHealth01() const
{
    float TotalHealth = 0.0f;
    int32 Count = 0;
    for (const FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        if (!Corner.bSteeringAxle || Corner.CornerId.IsNone())
        {
            continue;
        }

        TotalHealth += FMath::Clamp(Corner.SteeringHealth01, 0.0f, 1.0f);
        ++Count;
    }

    return Count > 0 ? TotalHealth / static_cast<float>(Count) : 1.0f;
}

bool UCRVehicleHandlingDamageComponent::ResetCorner(FName CornerId)
{
    FCRVehicleCornerDamageSlot* Corner = FindCornerById(CornerId);
    if (!Corner)
    {
        return false;
    }

    Corner->TireHealth01 = 1.0f;
    Corner->SuspensionHealth01 = 1.0f;
    Corner->SteeringHealth01 = 1.0f;

    ApplyCornerDamageToChaos(*Corner);
    OnCornerDamage.Broadcast(CornerId, 0.0f, 0.0f, 0.0f, 0.0f);
    return true;
}

void UCRVehicleHandlingDamageComponent::ResetAllCorners()
{
    for (FCRVehicleCornerDamageSlot& Corner : Corners)
    {
        Corner.TireHealth01 = 1.0f;
        Corner.SuspensionHealth01 = 1.0f;
        Corner.SteeringHealth01 = 1.0f;

        ApplyCornerDamageToChaos(Corner);
        OnCornerDamage.Broadcast(Corner.CornerId, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}
