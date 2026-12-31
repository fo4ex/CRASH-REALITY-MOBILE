#include "CRImpactDamageComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UCRImpactDamageComponent::UCRImpactDamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRImpactDamageComponent::BeginPlay()
{
    Super::BeginPlay();
    BindCollisionComponents();
}

void UCRImpactDamageComponent::BindCollisionComponents()
{
    AActor* Owner = GetOwner();
    if (!Owner) return;

    TArray<UPrimitiveComponent*> Components;
    Owner->GetComponents<UPrimitiveComponent>(Components);

    for (UPrimitiveComponent* Component : Components)
    {
        if (!IsValid(Component) || BoundComponents.Contains(Component)) continue;
        Component->OnComponentHit.AddUniqueDynamic(this, &UCRImpactDamageComponent::HandleComponentHit);
        BoundComponents.Add(Component);
    }
}

void UCRImpactDamageComponent::HandleComponentHit(
    UPrimitiveComponent* HitComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    FVector NormalImpulse,
    const FHitResult& Hit)
{
    if (!IsValid(HitComponent) || OtherActor == GetOwner()) return;

    const FVector ContactVelocity = HitComponent->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint);
    const float SpeedCmPerSecond = ContactVelocity.Size();

    if (SpeedCmPerSecond < MinimumImpactSpeedCmPerSecond) return;

    const float MassKg = FMath::Max(1.0f, HitComponent->GetMass());
    const float SpeedMetersPerSecond = SpeedCmPerSecond * 0.01f;
    const float EnergyJoules = 0.5f * MassKg * FMath::Square(SpeedMetersPerSecond);

    const float HitDamage = FMath::Clamp(EnergyJoules / FMath::Max(1.0f, EnergyForFullDamageJoules), 0.0f, 1.0f);
    if (HitDamage <= KINDA_SMALL_NUMBER) return;

    AccumulatedDamage01 = 1.0f - (1.0f - AccumulatedDamage01) * (1.0f - HitDamage * DamageRetentionPerHit);
    OnImpactDamage.Broadcast(HitComponent, EnergyJoules, HitDamage, Hit);
}