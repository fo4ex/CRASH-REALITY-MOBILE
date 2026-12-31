#include "VehicleDamage/CRStructuralDestructionComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GameFramework/Actor.h"

UCRStructuralDestructionComponent::UCRStructuralDestructionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRStructuralDestructionComponent::BeginPlay()
{
    Super::BeginPlay();
    BindGeometryCollections();
}

void UCRStructuralDestructionComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    UnbindGeometryCollections();
    Super::EndPlay(EndPlayReason);
}

void UCRStructuralDestructionComponent::BindGeometryCollections()
{
    UnbindGeometryCollections();

    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    if (bAutoDiscoverGeometryCollections)
    {
        TArray<UGeometryCollectionComponent*> FoundCollections;
        Owner->GetComponents<UGeometryCollectionComponent>(FoundCollections);

        for (int32 Index = 0; Index < FoundCollections.Num(); ++Index)
        {
            UGeometryCollectionComponent* FoundCollection = FoundCollections[Index];
            if (!IsValid(FoundCollection) || FindBinding(FoundCollection))
            {
                continue;
            }

            FCRStructuralCollectionBinding Binding;
            Binding.Collection = FoundCollection;
            Binding.CollectionId = FName(*FString::Printf(
                TEXT("GeometryCollection_%d"), Index));
            Collections.Add(Binding);
        }
    }

    for (FCRStructuralCollectionBinding& Binding : Collections)
    {
        UGeometryCollectionComponent* Collection = Binding.Collection.Get();
        if (!IsValid(Collection) || BoundCollections.Contains(Collection))
        {
            continue;
        }

        Collection->SetNotifyRigidBodyCollision(true);
        Collection->OnComponentHit.AddUniqueDynamic(
            this, &UCRStructuralDestructionComponent::HandleGeometryCollectionHit);
        BoundCollections.Add(Collection);
    }
}

void UCRStructuralDestructionComponent::UnbindGeometryCollections()
{
    for (UGeometryCollectionComponent* Collection : BoundCollections)
    {
        if (IsValid(Collection))
        {
            Collection->OnComponentHit.RemoveDynamic(
                this, &UCRStructuralDestructionComponent::HandleGeometryCollectionHit);
        }
    }

    BoundCollections.Reset();
}

FCRStructuralCollectionBinding* UCRStructuralDestructionComponent::FindBinding(
    const UGeometryCollectionComponent* Collection)
{
    if (!Collection)
    {
        return nullptr;
    }

    return Collections.FindByPredicate(
        [Collection](const FCRStructuralCollectionBinding& Binding)
        {
            return Binding.Collection.Get() == Collection;
        });
}

const FCRStructuralCollectionBinding* UCRStructuralDestructionComponent::FindBinding(
    const UGeometryCollectionComponent* Collection) const
{
    if (!Collection)
    {
        return nullptr;
    }

    return Collections.FindByPredicate(
        [Collection](const FCRStructuralCollectionBinding& Binding)
        {
            return Binding.Collection.Get() == Collection;
        });
}

void UCRStructuralDestructionComponent::HandleGeometryCollectionHit(
    UPrimitiveComponent* HitComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    FVector NormalImpulse,
    const FHitResult& Hit)
{
    UGeometryCollectionComponent* Collection =
        Cast<UGeometryCollectionComponent>(HitComponent);

    if (!IsValid(Collection) || OtherActor == GetOwner())
    {
        return;
    }

    float ImpactImpulseMagnitude = NormalImpulse.Size();

    // A swept hit can have no solver impulse. Estimate momentum only when the
    // other body is simulating; this is a fallback, not a measured solver impulse.
    if (ImpactImpulseMagnitude <= KINDA_SMALL_NUMBER
        && IsValid(OtherComponent) && OtherComponent->IsSimulatingPhysics())
    {
        const FVector ContactVelocity =
            OtherComponent->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint);
        ImpactImpulseMagnitude =
            FMath::Max(1.0f, OtherComponent->GetMass())
            * ContactVelocity.Size();
    }

    ApplyImpactToCollection(
        Collection,
        Hit.Item,
        Hit.ImpactPoint,
        ImpactImpulseMagnitude);
}

bool UCRStructuralDestructionComponent::ApplyImpactToCollection(
    UGeometryCollectionComponent* Collection,
    int32 ItemIndex,
    FVector WorldImpactPoint,
    float ImpactImpulseMagnitude)
{
    const FCRStructuralCollectionBinding* Binding = FindBinding(Collection);
    if (!Binding || !IsValid(Collection)
        || ImpactImpulseMagnitude < Binding->MinimumImpactImpulse)
    {
        return false;
    }

    const float ScaledStrain = FMath::Min(
        ImpactImpulseMagnitude * FMath::Max(0.0f, Binding->StrainPerImpulseUnit),
        FMath::Max(0.0f, Binding->MaximumStrainPerImpact));

    if (ScaledStrain <= KINDA_SMALL_NUMBER)
    {
        return false;
    }

    return ApplyStrainToCollection(
        Collection, ItemIndex, WorldImpactPoint, ScaledStrain);
}

bool UCRStructuralDestructionComponent::ApplyStrainToCollection(
    UGeometryCollectionComponent* Collection,
    int32 ItemIndex,
    FVector WorldImpactPoint,
    float Strain)
{
    FCRStructuralCollectionBinding* Binding = FindBinding(Collection);
    if (!Binding || !IsValid(Collection) || Strain <= KINDA_SMALL_NUMBER)
    {
        return false;
    }

    // FHitResult::Item identifies the Geometry Collection piece. If a custom
    // caller does not have a piece index, apply strain at the root cluster.
    const int32 SafeItemIndex = ItemIndex >= 0
        ? ItemIndex : Collection->GetRootIndex();

    if (SafeItemIndex < 0)
    {
        return false;
    }

    const float SafeRadius = FMath::Max(0.0f, Binding->StrainRadiusCm);
    const int32 SafePropagationDepth = FMath::Max(0, Binding->PropagationDepth);
    const float SafePropagationFactor =
        FMath::Clamp(Binding->PropagationFactor, 0.0f, 1.0f);

    if (Binding->bUseInternalStrain)
    {
        Collection->ApplyInternalStrain(
            SafeItemIndex,
            WorldImpactPoint,
            SafeRadius,
            SafePropagationDepth,
            SafePropagationFactor,
            Strain);
    }
    else
    {
        Collection->ApplyExternalStrain(
            SafeItemIndex,
            WorldImpactPoint,
            SafeRadius,
            SafePropagationDepth,
            SafePropagationFactor,
            Strain);
    }

    OnStructuralStrainApplied.Broadcast(
        Collection,
        Binding->CollectionId,
        SafeItemIndex,
        Strain,
        WorldImpactPoint);

    return true;
}
