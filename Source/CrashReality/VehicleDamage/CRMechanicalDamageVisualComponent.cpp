#include "VehicleDamage/CRMechanicalDamageVisualComponent.h"

#include "Components/PrimitiveComponent.h"
#include "VehicleDamage/CRMeshDeformationComponent.h"

UCRMechanicalDamageVisualComponent::UCRMechanicalDamageVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRMechanicalDamageVisualComponent::BeginPlay()
{
    Super::BeginPlay();
    BindZoneCollisionComponents();
}

void UCRMechanicalDamageVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    UnbindZoneCollisionComponents();
    Super::EndPlay(EndPlayReason);
}

void UCRMechanicalDamageVisualComponent::BindZoneCollisionComponents()
{
    for (FCRMechanicalDamageZone& Zone : Zones)
    {
        if (UPrimitiveComponent* Proxy = Zone.HitProxy.Get())
        {
            Proxy->SetNotifyRigidBodyCollision(true);
            Proxy->OnComponentHit.AddUniqueDynamic(
                this, &UCRMechanicalDamageVisualComponent::HandleZoneHit);
        }
    }
}

void UCRMechanicalDamageVisualComponent::UnbindZoneCollisionComponents()
{
    for (FCRMechanicalDamageZone& Zone : Zones)
    {
        if (UPrimitiveComponent* Proxy = Zone.HitProxy.Get())
        {
            Proxy->OnComponentHit.RemoveDynamic(
                this, &UCRMechanicalDamageVisualComponent::HandleZoneHit);
        }
    }
}

FCRMechanicalDamageZone* UCRMechanicalDamageVisualComponent::FindZoneById(FName ZoneId)
{
    return Zones.FindByPredicate(
        [ZoneId](const FCRMechanicalDamageZone& Zone)
        {
            return Zone.ZoneId == ZoneId;
        });
}

FCRMechanicalDamageZone* UCRMechanicalDamageVisualComponent::FindZoneByProxy(
    const UPrimitiveComponent* Component)
{
    if (!Component)
    {
        return nullptr;
    }

    return Zones.FindByPredicate(
        [Component](const FCRMechanicalDamageZone& Zone)
        {
            return Zone.HitProxy.Get() == Component;
        });
}

void UCRMechanicalDamageVisualComponent::HandleZoneHit(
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

    FCRMechanicalDamageZone* Zone = FindZoneByProxy(HitComponent);
    if (!Zone || Zone->ZoneId.IsNone())
    {
        return;
    }

    const float DamageDose = FMath::Clamp(
        NormalImpulse.Size() / FMath::Max(1.0f, Zone->ImpulseForFullDamage),
        0.0f, 1.0f);
    if (DamageDose <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    FVector DeformationDirection = NormalImpulse.GetSafeNormal();
    if (DeformationDirection.IsNearlyZero())
    {
        DeformationDirection = -Hit.ImpactNormal;
    }

    ApplyMechanicalDamage(
        Zone->ZoneId, Hit.ImpactPoint, DeformationDirection, DamageDose);
}

void UCRMechanicalDamageVisualComponent::ApplyMechanicalDamage(
    FName ZoneId,
    FVector WorldImpactPoint,
    FVector WorldDeformationDirection,
    float Damage01)
{
    FCRMechanicalDamageZone* Zone = FindZoneById(ZoneId);
    if (!Zone || !IsValid(Zone->DeformationTarget))
    {
        return;
    }

    const float SafeDose = FMath::Clamp(Damage01, 0.0f, 1.0f);
    if (SafeDose <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    const float PreviousDamage = FMath::Clamp(Zone->Damage01, 0.0f, 1.0f);
    Zone->Damage01 = 1.0f - (1.0f - PreviousDamage) * (1.0f - SafeDose);
    const float IncrementalDamage = Zone->Damage01 - PreviousDamage;

    const float Radius = FMath::Max(
        1.0f, Zone->MaxInfluenceRadiusCm * FMath::Sqrt(IncrementalDamage));

    if (Zone->VisualMode == ECRMechanicalVisualMode::Bend)
    {
        const float Displacement = Zone->MaxBendDisplacementCm * IncrementalDamage;
        Zone->DeformationTarget->ApplyBend(
            WorldImpactPoint, WorldDeformationDirection, Radius, Displacement);
    }
    else
    {
        const float Depth = Zone->MaxDentDepthCm * IncrementalDamage;
        Zone->DeformationTarget->ApplyDent(WorldImpactPoint, Radius, Depth);
    }

    OnMechanicalZoneDamaged.Broadcast(
        ZoneId, Zone->Damage01, WorldImpactPoint, WorldDeformationDirection);
}

float UCRMechanicalDamageVisualComponent::GetZoneDamage(FName ZoneId) const
{
    const FCRMechanicalDamageZone* Zone = Zones.FindByPredicate(
        [ZoneId](const FCRMechanicalDamageZone& Entry)
        {
            return Entry.ZoneId == ZoneId;
        });

    return Zone ? FMath::Clamp(Zone->Damage01, 0.0f, 1.0f) : 0.0f;
}

bool UCRMechanicalDamageVisualComponent::RepairZone(FName ZoneId)
{
    FCRMechanicalDamageZone* Zone = FindZoneById(ZoneId);
    if (!Zone)
    {
        return false;
    }

    Zone->Damage01 = 0.0f;
    if (IsValid(Zone->DeformationTarget))
    {
        Zone->DeformationTarget->ResetDeformation();
    }

    OnMechanicalZoneDamaged.Broadcast(
        ZoneId, 0.0f, FVector::ZeroVector, FVector::ZeroVector);
    return true;
}

void UCRMechanicalDamageVisualComponent::RepairAllZones()
{
    for (FCRMechanicalDamageZone& Zone : Zones)
    {
        Zone.Damage01 = 0.0f;
        if (IsValid(Zone.DeformationTarget))
        {
            Zone.DeformationTarget->ResetDeformation();
        }

        OnMechanicalZoneDamaged.Broadcast(
            Zone.ZoneId, 0.0f, FVector::ZeroVector, FVector::ZeroVector);
    }
}
