#include "VehicleDamage/CRVehiclePartComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

UCRVehiclePartComponent::UCRVehiclePartComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UCRVehiclePartComponent::BeginPlay()
{
    Super::BeginPlay();

    for (FCRVehiclePartSlot& Slot : Parts)
    {
        UPrimitiveComponent* Part = Slot.PartComponent.Get();
        if (!IsValid(Part))
        {
            continue;
        }

        if (USceneComponent* AttachParent = Part->GetAttachParent())
        {
            Slot.OriginalAttachParent = AttachParent;
            Slot.OriginalRelativeTransform = Part->GetRelativeTransform();
        }
        else if (GetOwner() && GetOwner()->GetRootComponent())
        {
            Slot.OriginalAttachParent = GetOwner()->GetRootComponent();
            Slot.OriginalRelativeTransform = Part->GetComponentTransform().GetRelativeTransform(
                GetOwner()->GetRootComponent()->GetComponentTransform());
        }

        if (!Slot.ParentBody || !Slot.ParentBody->IsSimulatingPhysics())
        {
            UPrimitiveComponent* OriginalParentBody =
                Cast<UPrimitiveComponent>(Slot.OriginalAttachParent.Get());
            if (IsValid(OriginalParentBody) && OriginalParentBody->IsSimulatingPhysics())
            {
                Slot.ParentBody = OriginalParentBody;
            }
            else if (GetOwner())
            {
                UPrimitiveComponent* RootBody =
                    Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent());
                if (IsValid(RootBody) && RootBody->IsSimulatingPhysics())
                {
                    Slot.ParentBody = RootBody;
                }
            }
        }

        Part->SetNotifyRigidBodyCollision(true);
        Part->OnComponentHit.AddUniqueDynamic(
            this, &UCRVehiclePartComponent::HandleComponentHit);

        if (Slot.State == ECRVehiclePartState::Attached)
        {
            CreateConstraintForPart(Slot);
        }
    }
}

void UCRVehiclePartComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Physics constraints may break from simulated force, independently of OnComponentHit.
    for (FCRVehiclePartSlot& Slot : Parts)
    {
        if (Slot.State == ECRVehiclePartState::Attached
            && IsValid(Slot.RuntimeConstraint)
            && Slot.RuntimeConstraint->IsBroken())
        {
            HandleConstraintBreak(Slot);
        }
    }
}

void UCRVehiclePartComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (FCRVehiclePartSlot& Slot : Parts)
    {
        if (UPrimitiveComponent* Part = Slot.PartComponent.Get())
        {
            Part->OnComponentHit.RemoveDynamic(
                this, &UCRVehiclePartComponent::HandleComponentHit);
        }
        ReleaseConstraint(Slot);
    }

    Super::EndPlay(EndPlayReason);
}

int32 UCRVehiclePartComponent::FindPartIndex(FName PartId) const
{
    return Parts.IndexOfByPredicate(
        [PartId](const FCRVehiclePartSlot& Slot)
        {
            return Slot.PartId == PartId;
        });
}

bool UCRVehiclePartComponent::CreateConstraintForPart(FCRVehiclePartSlot& Slot)
{
    UPrimitiveComponent* Part = Slot.PartComponent.Get();
    UPrimitiveComponent* Parent = Slot.ParentBody.Get();

    if (!IsValid(Part) || !IsValid(Parent) || Part == Parent
        || !Parent->IsSimulatingPhysics())
    {
        return false;
    }

    ReleaseConstraint(Slot);

    const FTransform PartWorldTransform = Part->GetComponentTransform();
    Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Part->SetSimulatePhysics(true);

    if (!Part->IsSimulatingPhysics())
    {
        Part->SetSimulatePhysics(false);
        if (IsValid(Slot.OriginalAttachParent))
        {
            Part->AttachToComponent(
                Slot.OriginalAttachParent,
                FAttachmentTransformRules::KeepWorldTransform);
            Part->SetRelativeTransform(Slot.OriginalRelativeTransform);
        }
        return false;
    }

    const FName ConstraintName(*FString::Printf(
        TEXT("CRPartConstraint_%s"), *Slot.PartId.ToString()));

    UPhysicsConstraintComponent* Constraint =
        NewObject<UPhysicsConstraintComponent>(GetOwner(), ConstraintName, RF_Transient);

    if (!Constraint)
    {
        Part->SetSimulatePhysics(false);
        if (IsValid(Slot.OriginalAttachParent))
        {
            Part->AttachToComponent(
                Slot.OriginalAttachParent,
                FAttachmentTransformRules::KeepWorldTransform);
            Part->SetRelativeTransform(Slot.OriginalRelativeTransform);
        }
        return false;
    }

    Constraint->SetupAttachment(Parent);
    Constraint->SetWorldTransform(PartWorldTransform);
    Constraint->RegisterComponent();
    Constraint->SetConstrainedComponents(Parent, NAME_None, Part, NAME_None);
    Constraint->SetDisableCollision(true);

    // Lock translation for a rigid attachment.
    Constraint->SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
    Constraint->SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
    Constraint->SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);

    if (Slot.bUseHingeConstraint)
    {
        Constraint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
        Constraint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
        Constraint->SetAngularTwistLimit(
            EAngularConstraintMotion::ACM_Limited,
            FMath::Clamp(Slot.HingeLimitDegrees, 0.0f, 180.0f));
    }
    else
    {
        Constraint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
        Constraint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
        Constraint->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.0f);
    }

    Constraint->SetLinearBreakable(
        true, FMath::Max(1.0f, Slot.ConstraintLinearBreakThreshold));
    Constraint->SetAngularBreakable(
        true, FMath::Max(1.0f, Slot.ConstraintAngularBreakThreshold));

    Slot.RuntimeConstraint = Constraint;
    return true;
}

void UCRVehiclePartComponent::ReleaseConstraint(FCRVehiclePartSlot& Slot)
{
    if (UPhysicsConstraintComponent* Constraint = Slot.RuntimeConstraint.Get())
    {
        Constraint->BreakConstraint();
        Constraint->DestroyComponent();
    }
    Slot.RuntimeConstraint = nullptr;
}

void UCRVehiclePartComponent::HandleConstraintBreak(FCRVehiclePartSlot& Slot)
{
    if (Slot.State != ECRVehiclePartState::Attached)
    {
        return;
    }

    ReleaseConstraint(Slot);
    if (UPrimitiveComponent* Part = Slot.PartComponent.Get())
    {
        Part->SetSimulatePhysics(true);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }

    Slot.State = ECRVehiclePartState::Detached;
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
}

void UCRVehiclePartComponent::HandleComponentHit(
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

    for (FCRVehiclePartSlot& Slot : Parts)
    {
        if (Slot.PartComponent != HitComponent
            || Slot.State != ECRVehiclePartState::Attached)
        {
            continue;
        }

        const float Magnitude = NormalImpulse.Size();
        if (Magnitude >= Slot.BreakImpulseThreshold)
        {
            BreakPart(Slot.PartId);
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
    if (Index == INDEX_NONE)
    {
        return false;
    }

    FCRVehiclePartSlot& Slot = Parts[Index];
    UPrimitiveComponent* Part = Slot.PartComponent.Get();
    if (!IsValid(Part) || Slot.State != ECRVehiclePartState::Attached)
    {
        return false;
    }

    ReleaseConstraint(Slot);
    Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    Part->SetSimulatePhysics(true);
    Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Part->AddImpulse(Impulse, NAME_None, true);

    Slot.State = ECRVehiclePartState::Detached;
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

bool UCRVehiclePartComponent::BreakPart(FName PartId)
{
    const int32 Index = FindPartIndex(PartId);
    if (Index == INDEX_NONE)
    {
        return false;
    }

    FCRVehiclePartSlot& Slot = Parts[Index];
    UPrimitiveComponent* Part = Slot.PartComponent.Get();
    if (!IsValid(Part) || Slot.State == ECRVehiclePartState::Broken)
    {
        return false;
    }

    ReleaseConstraint(Slot);
    Part->SetSimulatePhysics(false);
    Part->SetVisibility(false, true);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Slot.State = ECRVehiclePartState::Broken;
    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

bool UCRVehiclePartComponent::RepairPart(FName PartId)
{
    const int32 Index = FindPartIndex(PartId);
    if (Index == INDEX_NONE || !IsValid(Parts[Index].PartComponent))
    {
        return false;
    }

    FCRVehiclePartSlot& Slot = Parts[Index];
    UPrimitiveComponent* Part = Slot.PartComponent.Get();
    USceneComponent* RestoreParent = Slot.OriginalAttachParent.Get();

    ReleaseConstraint(Slot);

    Part->SetSimulatePhysics(false);
    Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Part->SetVisibility(true, true);

    if (IsValid(RestoreParent))
    {
        Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Part->AttachToComponent(
            RestoreParent, FAttachmentTransformRules::KeepWorldTransform);
        Part->SetRelativeTransform(Slot.OriginalRelativeTransform);
    }
    else
    {
        return false;
    }

    Slot.State = ECRVehiclePartState::Attached;

    // Recreate the joint at the authored transform. If no simulating parent body
    // is configured, leave the part attached as a non-simulating fallback.
    if (!CreateConstraintForPart(Slot))
    {
        Part->SetSimulatePhysics(false);
        Part->AttachToComponent(
            RestoreParent, FAttachmentTransformRules::KeepWorldTransform);
        Part->SetRelativeTransform(Slot.OriginalRelativeTransform);
    }

    OnPartStateChanged.Broadcast(Slot.PartId, Slot.State);
    return true;
}

void UCRVehiclePartComponent::RepairAllParts()
{
    for (const FCRVehiclePartSlot& Slot : Parts)
    {
        RepairPart(Slot.PartId);
    }
}

ECRVehiclePartState UCRVehiclePartComponent::GetPartState(FName PartId) const
{
    const int32 Index = FindPartIndex(PartId);
    return Index == INDEX_NONE ? ECRVehiclePartState::Broken : Parts[Index].State;
}
