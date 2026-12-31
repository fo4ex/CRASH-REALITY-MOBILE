#include "VehicleDamage/CRGlassDamageComponent.h"
#include "Components/PrimitiveComponent.h"

UCRGlassDamageComponent::UCRGlassDamageComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UCRGlassDamageComponent::BeginPlay()
{
    Super::BeginPlay();
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (!Panel.GlassComponent) continue;
        Panel.GlassComponent->SetNotifyRigidBodyCollision(true);
        Panel.GlassComponent->OnComponentHit.AddDynamic(this, &UCRGlassDamageComponent::HandleComponentHit);
    }
}

void UCRGlassDamageComponent::HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HitComponent || OtherActor == GetOwner()) return;
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassComponent != HitComponent || Panel.State == ECRGlassState::Shattered) continue;
        const float Impulse = NormalImpulse.Size();
        if (Impulse >= Panel.ShatterImpulseThreshold) SetGlassState(Panel.GlassId, ECRGlassState::Shattered);
        else if (Impulse >= Panel.CrackImpulseThreshold && Panel.State == ECRGlassState::Intact) SetGlassState(Panel.GlassId, ECRGlassState::Cracked);
        return;
    }
}

bool UCRGlassDamageComponent::SetGlassState(FName GlassId, ECRGlassState NewState)
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassId != GlassId || !Panel.GlassComponent) continue;
        Panel.State = NewState;
        Panel.GlassComponent->SetVisibility(NewState != ECRGlassState::Shattered, true);
        Panel.GlassComponent->SetCollisionEnabled(NewState == ECRGlassState::Shattered ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
        OnGlassStateChanged.Broadcast(Panel.GlassId, Panel.State);
        return true;
    }
    return false;
}

void UCRGlassDamageComponent::RepairAllGlass()
{
    for (FCRGlassPanel& Panel : GlassPanels) SetGlassState(Panel.GlassId, ECRGlassState::Intact);
}
