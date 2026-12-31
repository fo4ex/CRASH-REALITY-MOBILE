#include "VehicleDamage/CRVehiclePartComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UCRVehiclePartComponent::UCRVehiclePartComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UCRVehiclePartComponent::BeginPlay()
{
    Super::BeginPlay();
    for (FCRVehiclePartSlot& Slot : Parts)
    {
        if (!Slot.PartComponent) continue;
        Slot.PartComponent->SetNotifyRigidBodyCollision(true);
        Slot.PartComponent->OnComponentHit.AddDynamic(this, &UCRVehiclePartComponent::HandleComponentHit);
    }
}

int32 UCRVehiclePartComponent::FindPartIndex(FName PartId) const
{
    return Parts.IndexOfByPredicate([PartId](const FCRVehiclePartSlot& Slot) { return Slot.PartId == PartId; });
}

void UCRVehiclePartComponent::HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HitComponent || OtherActor == GetOwner()) return;
    for (FCRVehiclePartSlot& Slot : Parts)
    {
        if (Slot.PartComponent != HitComponent || Slot.State != ECRVehiclePartState::Attached) continue;
        const float Magnitude = NormalImpulse.Size();
        if (Magnitude >= Slot.BreakImpulseThreshold)
        {
            Slot.State = ECRVehiclePartState::Broken;
            Slot.PartComponent->SetVisibility(false, true);
            Slot.PartComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
        }
        else if (Magnitude >= Slot.DetachImpulseThreshold)
        {
            DetachPart(Slot.PartId, NormalImpulse);
        }
        return;
    }
}

bool UCRVehiclePartComponent::DetachPart(FName PartId, FVector Impulse)
{
    const int32 Index = FindPartIndex(PartId);
    if (Index == INDEX_NONE) return false;
    FCRVehiclePartSlot& Slot = Parts[Index];
    if (!Slot.PartComponent || Slot.State != ECRVehiclePartState::Attached) return false;
    Slot.State = ECRVehiclePartState::Detached;
    Slot.PartComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    Slot.PartComponent->SetSimulatePhysics(true);
    Slot.PartComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Slot.PartComponent->AddImpulse(Impulse, NAME_None, true);
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

bool UCRVehiclePartComponent::BreakPart(FName PartId)
{
    const int32 Index = FindPartIndex(PartId);
    if (Index == INDEX_NONE || !Parts[Index].PartComponent || Parts[Index].State == ECRVehiclePartState::Broken) return false;
    FCRVehiclePartSlot& Slot = Parts[Index];
    Slot.State = ECRVehiclePartState::Broken;
    Slot.PartComponent->SetVisibility(false, true);
    Slot.PartComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

bool UCRVehiclePartComponent::RepairPart(FName PartId)
{
    const int32 Index = FindPartIndex(PartId);
    if (Index == INDEX_NONE || !Parts[Index].PartComponent) return false;
    FCRVehiclePartSlot& Slot = Parts[Index];
    Slot.PartComponent->SetSimulatePhysics(false);
    Slot.PartComponent->AttachToComponent(GetOwner()->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
    Slot.PartComponent->SetVisibility(true, true);
    Slot.PartComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Slot.State = ECRVehiclePartState::Attached;
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

void UCRVehiclePartComponent::RepairAllParts()
{
    for (const FCRVehiclePartSlot& Slot : Parts) RepairPart(Slot.PartId);
}
