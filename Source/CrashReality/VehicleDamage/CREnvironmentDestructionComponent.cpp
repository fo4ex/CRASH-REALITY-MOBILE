#include "VehicleDamage/CREnvironmentDestructionComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UCREnvironmentDestructionComponent::UCREnvironmentDestructionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCREnvironmentDestructionComponent::BeginPlay()
{
    Super::BeginPlay();
    BindDestructibleTargets();
}

void UCREnvironmentDestructionComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    for (FCREnvironmentDestructibleTarget& Target : Targets)
    {
        if (UPrimitiveComponent* Main = Target.MainComponent.Get())
        {
            Main->OnComponentHit.RemoveDynamic(
                this, &UCREnvironmentDestructionComponent::HandleTargetHit);
        }
    }

    for (const TPair<FName, FTimerHandle>& Entry : CleanupTimers)
    {
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(Entry.Value);
        }
    }
    CleanupTimers.Empty();

    Super::EndPlay(EndPlayReason);
}

void UCREnvironmentDestructionComponent::BindDestructibleTargets()
{
    // Construction scripts may regenerate a course at runtime; discard old debris timers.
    if (GetWorld())
    {
        for (const TPair<FName, FTimerHandle>& Entry : CleanupTimers)
        {
            GetWorld()->GetTimerManager().ClearTimer(Entry.Value);
        }
    }
    CleanupTimers.Empty();

    for (FCREnvironmentDestructibleTarget& Target : Targets)
    {
        UPrimitiveComponent* Main = Target.MainComponent.Get();
        if (IsValid(Main))
        {
            Main->SetNotifyRigidBodyCollision(true);
            Main->OnComponentHit.AddUniqueDynamic(
                this, &UCREnvironmentDestructionComponent::HandleTargetHit);
        }

        const float SafeMaximumHealth = FMath::Max(1.0f, Target.MaximumHealth);
        Target.CurrentHealth = Target.State == ECREnvironmentPropState::Intact
            ? SafeMaximumHealth
            : FMath::Clamp(Target.CurrentHealth, 0.0f, SafeMaximumHealth);

        for (FCREnvironmentFragment& FragmentEntry : Target.Fragments)
        {
            UPrimitiveComponent* Fragment = FragmentEntry.Component.Get();
            if (!IsValid(Fragment))
            {
                continue;
            }

            FragmentEntry.OriginalParent = Fragment->GetAttachParent();
            FragmentEntry.OriginalRelativeTransform = Fragment->GetRelativeTransform();
            FragmentEntry.OriginalWorldTransform = Fragment->GetComponentTransform();

            Fragment->SetSimulatePhysics(false);
            Fragment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Fragment->SetVisibility(false, true);
        }

        if (Target.State == ECREnvironmentPropState::Destroyed)
        {
            if (IsValid(Main))
            {
                Main->SetVisibility(false, true);
                Main->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
        }
    }
}

FCREnvironmentDestructibleTarget*
UCREnvironmentDestructionComponent::FindTargetById(FName TargetId)
{
    return Targets.FindByPredicate(
        [TargetId](const FCREnvironmentDestructibleTarget& Target)
        {
            return Target.TargetId == TargetId;
        });
}

const FCREnvironmentDestructibleTarget*
UCREnvironmentDestructionComponent::FindTargetById(FName TargetId) const
{
    return Targets.FindByPredicate(
        [TargetId](const FCREnvironmentDestructibleTarget& Target)
        {
            return Target.TargetId == TargetId;
        });
}

FCREnvironmentDestructibleTarget*
UCREnvironmentDestructionComponent::FindTargetByComponent(
    const UPrimitiveComponent* Component)
{
    if (!Component)
    {
        return nullptr;
    }

    return Targets.FindByPredicate(
        [Component](const FCREnvironmentDestructibleTarget& Target)
        {
            return Target.MainComponent.Get() == Component;
        });
}

void UCREnvironmentDestructionComponent::HandleTargetHit(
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

    FCREnvironmentDestructibleTarget* Target =
        FindTargetByComponent(HitComponent);

    if (!Target || Target->State == ECREnvironmentPropState::Destroyed)
    {
        return;
    }

    FVector EstimatedImpulse = NormalImpulse;
    float ImpactImpulseMagnitude = NormalImpulse.Size();

    // Swept blocking hits can report a zero NormalImpulse. For a moving
    // physics body, use its contact-point momentum as a coarse fallback.
    if (ImpactImpulseMagnitude <= KINDA_SMALL_NUMBER
        && IsValid(OtherComponent)
        && OtherComponent->IsSimulatingPhysics())
    {
        const FVector ContactVelocity =
            OtherComponent->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint);
        const float SpeedMetersPerSecond = ContactVelocity.Size() * 0.01f;
        const float OtherMassKg = FMath::Max(1.0f, OtherComponent->GetMass());

        ImpactImpulseMagnitude = OtherMassKg * SpeedMetersPerSecond;
        EstimatedImpulse = ContactVelocity.GetSafeNormal() * ImpactImpulseMagnitude;
    }

    ApplyImpact(
        Target->TargetId,
        ImpactImpulseMagnitude,
        Hit.ImpactPoint,
        Hit.ImpactNormal,
        EstimatedImpulse);
}

bool UCREnvironmentDestructionComponent::ApplyImpact(
    FName TargetId,
    float ImpactImpulseMagnitude,
    FVector WorldImpactPoint,
    FVector ImpactNormal,
    FVector ImpactImpulse)
{
    FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    if (!Target || Target->State == ECREnvironmentPropState::Destroyed
        || ImpactImpulseMagnitude <= 0.0f)
    {
        return false;
    }

    const float SafeMaxHealth = FMath::Max(1.0f, Target->MaximumHealth);
    const float Damage = SafeMaxHealth * FMath::Clamp(
        ImpactImpulseMagnitude / FMath::Max(1.0f, Target->ImpulseForFullDamage),
        0.0f, 1.0f);

    Target->CurrentHealth = FMath::Clamp(
        Target->CurrentHealth - Damage, 0.0f, SafeMaxHealth);

    if (Target->CurrentHealth <= KINDA_SMALL_NUMBER)
    {
        return DestroyTarget(
            TargetId, WorldImpactPoint, ImpactNormal, ImpactImpulse);
    }

    Target->State = ECREnvironmentPropState::Damaged;
    OnTargetChanged.Broadcast(
        TargetId, Target->State, Target->CurrentHealth, WorldImpactPoint);
    return true;
}

bool UCREnvironmentDestructionComponent::DestroyTarget(
    FName TargetId,
    FVector WorldImpactPoint,
    FVector ImpactNormal,
    FVector ImpactImpulse)
{
    FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    if (!Target || Target->State == ECREnvironmentPropState::Destroyed
        || !IsValid(Target->MainComponent))
    {
        return false;
    }

    Target->CurrentHealth = 0.0f;
    Target->State = ECREnvironmentPropState::Destroyed;

    Target->MainComponent->SetSimulatePhysics(false);
    Target->MainComponent->SetVisibility(false, true);
    Target->MainComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ReleaseTargetFragments(
        *Target, WorldImpactPoint, ImpactNormal, ImpactImpulse);

    if (Target->BreakEffect && GetWorld())
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this,
            Target->BreakEffect,
            WorldImpactPoint,
            ImpactNormal.IsNearlyZero() ? FRotator::ZeroRotator : ImpactNormal.Rotation());
    }

    if (Target->BreakSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this, Target->BreakSound, WorldImpactPoint);
    }

    OnTargetChanged.Broadcast(
        TargetId, Target->State, Target->CurrentHealth, WorldImpactPoint);
    return true;
}

void UCREnvironmentDestructionComponent::ReleaseTargetFragments(
    FCREnvironmentDestructibleTarget& Target,
    FVector WorldImpactPoint,
    FVector ImpactNormal,
    FVector ImpactImpulse)
{
    int32 FragmentCount = 0;
    for (const FCREnvironmentFragment& Entry : Target.Fragments)
    {
        if (IsValid(Entry.Component.Get()))
        {
            ++FragmentCount;
        }
    }

    for (FCREnvironmentFragment& Entry : Target.Fragments)
    {
        UPrimitiveComponent* Fragment = Entry.Component.Get();
        if (!IsValid(Fragment))
        {
            continue;
        }

        Fragment->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Fragment->SetVisibility(true, true);
        Fragment->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Fragment->SetSimulatePhysics(true);

        const FVector RadialDirection =
            (Fragment->GetComponentLocation() - WorldImpactPoint).GetSafeNormal();
        FVector ScatterDirection = RadialDirection
            + ImpactNormal.GetSafeNormal() * 0.35f
            + FMath::VRand() * 0.2f;

        if (ScatterDirection.IsNearlyZero())
        {
            ScatterDirection = FMath::VRand();
        }
        ScatterDirection.Normalize();

        const float SharedImpactImpulse = FragmentCount > 0
            ? ImpactImpulse.Size() * Target.FragmentImpulseScale
                / static_cast<float>(FragmentCount)
            : 0.0f;

        const float RandomImpulse = Target.RadialFragmentImpulse
            * FMath::FRandRange(0.7f, 1.3f);

        Fragment->AddImpulse(
            ScatterDirection * (SharedImpactImpulse + RandomImpulse),
            NAME_None, false);
        Fragment->AddAngularImpulseInRadians(
            FMath::VRand() * Target.FragmentAngularImpulse,
            NAME_None, false);
    }

    ClearCleanupTimer(Target.TargetId);

    if (Target.FragmentLifetimeSeconds > 0.0f && GetWorld())
    {
        FTimerHandle Handle;
        FTimerDelegate Delegate = FTimerDelegate::CreateUObject(
            this,
            &UCREnvironmentDestructionComponent::CleanupTargetFragments,
            Target.TargetId);

        GetWorld()->GetTimerManager().SetTimer(
            Handle, Delegate, Target.FragmentLifetimeSeconds, false);
        CleanupTimers.Add(Target.TargetId, Handle);
    }
}

void UCREnvironmentDestructionComponent::CleanupTargetFragments(FName TargetId)
{
    FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    if (!Target)
    {
        ClearCleanupTimer(TargetId);
        return;
    }

    for (FCREnvironmentFragment& Entry : Target->Fragments)
    {
        if (UPrimitiveComponent* Fragment = Entry.Component.Get())
        {
            Fragment->SetSimulatePhysics(false);
            Fragment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Fragment->SetVisibility(false, true);
        }
    }

    ClearCleanupTimer(TargetId);
}

void UCREnvironmentDestructionComponent::RestoreTargetFragments(
    FCREnvironmentDestructibleTarget& Target)
{
    ClearCleanupTimer(Target.TargetId);

    for (FCREnvironmentFragment& Entry : Target.Fragments)
    {
        UPrimitiveComponent* Fragment = Entry.Component.Get();
        if (!IsValid(Fragment))
        {
            continue;
        }

        Fragment->SetSimulatePhysics(false);
        Fragment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fragment->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

        if (USceneComponent* Parent = Entry.OriginalParent.Get())
        {
            Fragment->AttachToComponent(
                Parent, FAttachmentTransformRules::KeepWorldTransform);
            Fragment->SetRelativeTransform(Entry.OriginalRelativeTransform);
        }
        else
        {
            Fragment->SetWorldTransform(Entry.OriginalWorldTransform);
        }

        Fragment->SetVisibility(false, true);
    }
}

void UCREnvironmentDestructionComponent::ClearCleanupTimer(FName TargetId)
{
    if (FTimerHandle* Handle = CleanupTimers.Find(TargetId))
    {
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().ClearTimer(*Handle);
        }
        CleanupTimers.Remove(TargetId);
    }
}

float UCREnvironmentDestructionComponent::GetTargetHealth(FName TargetId) const
{
    const FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    if (!Target)
    {
        return 0.0f;
    }

    return FMath::Clamp(Target->CurrentHealth, 0.0f,
        FMath::Max(1.0f, Target->MaximumHealth));
}

ECREnvironmentPropState UCREnvironmentDestructionComponent::GetTargetState(
    FName TargetId) const
{
    const FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    return Target ? Target->State : ECREnvironmentPropState::Destroyed;
}

bool UCREnvironmentDestructionComponent::RepairTarget(FName TargetId)
{
    FCREnvironmentDestructibleTarget* Target = FindTargetById(TargetId);
    if (!Target || !IsValid(Target->MainComponent))
    {
        return false;
    }

    RestoreTargetFragments(*Target);

    Target->CurrentHealth = FMath::Max(1.0f, Target->MaximumHealth);
    Target->State = ECREnvironmentPropState::Intact;

    Target->MainComponent->SetSimulatePhysics(false);
    Target->MainComponent->SetVisibility(true, true);
    Target->MainComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

    OnTargetChanged.Broadcast(
        TargetId, Target->State, Target->CurrentHealth,
        Target->MainComponent->GetComponentLocation());
    return true;
}

void UCREnvironmentDestructionComponent::RepairAllTargets()
{
    for (const FCREnvironmentDestructibleTarget& Target : Targets)
    {
        RepairTarget(Target.TargetId);
    }
}
