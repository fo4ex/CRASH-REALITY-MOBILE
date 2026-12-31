#include "VehicleDamage/CRPanelDamageComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UCRPanelDamageComponent::UCRPanelDamageComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UCRPanelDamageComponent::BeginPlay()
{
    Super::BeginPlay();
    AActor* Owner = GetOwner();
    if (!Owner) return;
    TArray<UPrimitiveComponent*> Primitives;
    Owner->GetComponents<UPrimitiveComponent>(Primitives);
    for (UPrimitiveComponent* Primitive : Primitives)
    {
        if (Primitive)
        {
            Primitive->SetNotifyRigidBodyCollision(true);
            Primitive->OnComponentHit.AddDynamic(this, &UCRPanelDamageComponent::HandleComponentHit);
        }
    }
}

int32 UCRPanelDamageComponent::FindZoneIndex(FName ZoneId) const
{
    return Zones.IndexOfByPredicate([ZoneId](const FCRPanelDamageZone& Zone) { return Zone.ZoneId == ZoneId; });
}

float UCRPanelDamageComponent::GetZoneDamage(FName ZoneId) const
{
    const int32 Index = FindZoneIndex(ZoneId);
    return Index != INDEX_NONE ? Zones[Index].Damage : 0.0f;
}

void UCRPanelDamageComponent::ResetAllDamage()
{
    for (FCRPanelDamageZone& Zone : Zones)
    {
        Zone.Damage = 0.0f;
        OnPanelDamageChanged.Broadcast(Zone.ZoneId, Zone.Damage, FVector::ZeroVector);
    }
}

void UCRPanelDamageComponent::HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HitComponent || OtherActor == GetOwner()) return;
    const FString Prefix(TEXT("CRZone_"));
    for (const FName& Tag : HitComponent->ComponentTags)
    {
        const FString TagText = Tag.ToString();
        if (!TagText.StartsWith(Prefix)) continue;
        const FName ZoneId(*TagText.RightChop(Prefix.Len()));
        const int32 Index = FindZoneIndex(ZoneId);
        if (Index == INDEX_NONE) continue;
        FCRPanelDamageZone& Zone = Zones[Index];
        const float AddedDamage = FMath::Clamp(NormalImpulse.Size() / FMath::Max(Zone.FullDamageImpulse, 1.0f), 0.0f, 0.65f);
        Zone.Damage = FMath::Clamp(Zone.Damage + AddedDamage, 0.0f, 1.0f);
        OnPanelDamageChanged.Broadcast(Zone.ZoneId, Zone.Damage, Hit.ImpactPoint);
        return;
    }
}
