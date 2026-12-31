#include "VehicleDamage/CRGlassDamageComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UCRGlassDamageComponent::UCRGlassDamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRGlassDamageComponent::BeginPlay()
{
    Super::BeginPlay();

    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (UPrimitiveComponent* Glass = Panel.GlassComponent.Get())
        {
            Glass->SetNotifyRigidBodyCollision(true);
            Glass->OnComponentHit.AddUniqueDynamic(
                this, &UCRGlassDamageComponent::HandleComponentHit);
        }

        for (FCRGlassShardPart& ShardPart : Panel.Shards)
        {
            UPrimitiveComponent* Shard = ShardPart.ShardComponent.Get();
            if (!IsValid(Shard))
            {
                continue;
            }

            ShardPart.OriginalAttachParent = Shard->GetAttachParent();
            ShardPart.OriginalRelativeTransform = Shard->GetRelativeTransform();
            ShardPart.OriginalWorldTransform = Shard->GetComponentTransform();

            Shard->SetSimulatePhysics(false);
            Shard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Shard->SetVisibility(false, true);
        }
    }
}

void UCRGlassDamageComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (UPrimitiveComponent* Glass = Panel.GlassComponent.Get())
        {
            Glass->OnComponentHit.RemoveDynamic(
                this, &UCRGlassDamageComponent::HandleComponentHit);
        }
    }

    ClearShardCleanupTimers();
    Super::EndPlay(EndPlayReason);
}

void UCRGlassDamageComponent::HandleComponentHit(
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

    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassComponent != HitComponent
            || Panel.State == ECRGlassState::Shattered)
        {
            continue;
        }

        const float ImpulseMagnitude = NormalImpulse.Size();
        if (ImpulseMagnitude >= Panel.ShatterImpulseThreshold)
        {
            ShatterPanel(Panel, Hit.ImpactPoint, NormalImpulse, Hit.ImpactNormal);
        }
        else if (ImpulseMagnitude >= Panel.CrackImpulseThreshold
            && Panel.State == ECRGlassState::Intact)
        {
            SetGlassState(Panel.GlassId, ECRGlassState::Cracked);
        }
        return;
    }
}

bool UCRGlassDamageComponent::SetGlassState(
    FName GlassId, ECRGlassState NewState)
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassId != GlassId || !IsValid(Panel.GlassComponent))
        {
            continue;
        }

        if (NewState == ECRGlassState::Shattered)
        {
            return ShatterPanel(
                Panel,
                Panel.GlassComponent->GetComponentLocation(),
                FVector::ZeroVector,
                Panel.GlassComponent->GetForwardVector());
        }

        if (Panel.State == ECRGlassState::Shattered)
        {
            RestorePanelShards(Panel);
        }

        Panel.State = NewState;
        Panel.GlassComponent->SetVisibility(true, true);
        Panel.GlassComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        OnGlassStateChanged.Broadcast(Panel.GlassId, Panel.State);
        return true;
    }

    return false;
}

bool UCRGlassDamageComponent::ShatterGlass(
    FName GlassId,
    FVector WorldImpactPoint,
    FVector ImpactImpulse,
    FVector ImpactNormal)
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassId == GlassId)
        {
            return ShatterPanel(
                Panel, WorldImpactPoint, ImpactImpulse, ImpactNormal);
        }
    }

    return false;
}

bool UCRGlassDamageComponent::ShatterPanel(
    FCRGlassPanel& Panel,
    FVector WorldImpactPoint,
    FVector ImpactImpulse,
    FVector ImpactNormal)
{
    UPrimitiveComponent* Glass = Panel.GlassComponent.Get();
    if (!IsValid(Glass) || Panel.State == ECRGlassState::Shattered)
    {
        return false;
    }

    Panel.State = ECRGlassState::Shattered;
    Glass->SetVisibility(false, true);
    Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    int32 ValidShardCount = 0;
    for (const FCRGlassShardPart& Entry : Panel.Shards)
    {
        if (IsValid(Entry.ShardComponent.Get()))
        {
            ++ValidShardCount;
        }
    }

    int32 ReleasedShardCount = 0;

    for (FCRGlassShardPart& ShardPart : Panel.Shards)
    {
        UPrimitiveComponent* Shard = ShardPart.ShardComponent.Get();
        if (!IsValid(Shard))
        {
            continue;
        }

        const TWeakObjectPtr<UPrimitiveComponent> ShardKey(Shard);
        if (FTimerHandle* ExistingTimer = ShardCleanupTimers.Find(ShardKey))
        {
            if (GetWorld())
            {
                GetWorld()->GetTimerManager().ClearTimer(*ExistingTimer);
            }
            ShardCleanupTimers.Remove(ShardKey);
        }

        Shard->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Shard->SetVisibility(true, true);
        Shard->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Shard->SetNotifyRigidBodyCollision(true);
        Shard->SetSimulatePhysics(true);

        const FVector RadialDirection =
            (Shard->GetComponentLocation() - WorldImpactPoint).GetSafeNormal();
        const FVector NormalDirection = ImpactNormal.GetSafeNormal();
        const FVector ImpulseDirection = ImpactImpulse.GetSafeNormal();
        FVector ScatterDirection =
            RadialDirection + NormalDirection * 0.45f
            + ImpulseDirection * 0.25f + FMath::VRand() * 0.18f;

        if (ScatterDirection.IsNearlyZero())
        {
            ScatterDirection = FMath::VRand();
        }
        ScatterDirection.Normalize();

        const float DistributedImpactImpulse = ValidShardCount > 0
            ? ImpactImpulse.Size() * Panel.ShardImpulseScale
                / static_cast<float>(ValidShardCount)
            : 0.0f;
        const float RandomImpulse = Panel.RadialShardImpulse
            * FMath::FRandRange(0.65f, 1.35f);
        const float TotalImpulse = DistributedImpactImpulse + RandomImpulse;

        Shard->AddImpulse(ScatterDirection * TotalImpulse, NAME_None, false);
        Shard->AddAngularImpulseInRadians(
            FMath::VRand() * Panel.ShardAngularImpulse, NAME_None, false);

        ++ReleasedShardCount;

        if (Panel.ShardLifetimeSeconds > 0.0f && GetWorld())
        {
            TWeakObjectPtr<UCRGlassDamageComponent> WeakThis(this);
            TWeakObjectPtr<UPrimitiveComponent> WeakShard(Shard);
            FTimerHandle CleanupHandle;

            FTimerDelegate CleanupDelegate = FTimerDelegate::CreateLambda(
                [WeakThis, WeakShard]()
                {
                    if (UCRGlassDamageComponent* Self = WeakThis.Get())
                    {
                        Self->DeactivateShard(WeakShard.Get());
                    }
                    else if (UPrimitiveComponent* ExpiredOwnerShard = WeakShard.Get())
                    {
                        ExpiredOwnerShard->SetSimulatePhysics(false);
                        ExpiredOwnerShard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        ExpiredOwnerShard->SetVisibility(false, true);
                    }
                });

            GetWorld()->GetTimerManager().SetTimer(
                CleanupHandle, CleanupDelegate, Panel.ShardLifetimeSeconds, false);
            ShardCleanupTimers.Add(WeakShard, CleanupHandle);
        }
    }

    if (Panel.ShatterEffect && GetWorld())
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this,
            Panel.ShatterEffect,
            WorldImpactPoint,
            ImpactNormal.IsNearlyZero() ? FRotator::ZeroRotator : ImpactNormal.Rotation(),
            FVector::OneVector,
            true,
            true,
            ENCPoolMethod::AutoRelease,
            true);
    }

    if (Panel.ShatterSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this, Panel.ShatterSound, WorldImpactPoint);
    }

    OnGlassStateChanged.Broadcast(Panel.GlassId, Panel.State);
    OnGlassShattered.Broadcast(
        Panel.GlassId, WorldImpactPoint, ImpactImpulse, ReleasedShardCount);

    return true;
}

void UCRGlassDamageComponent::DeactivateShard(UPrimitiveComponent* Shard)
{
    if (!IsValid(Shard))
    {
        return;
    }

    Shard->SetSimulatePhysics(false);
    Shard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shard->SetVisibility(false, true);
    ShardCleanupTimers.Remove(TWeakObjectPtr<UPrimitiveComponent>(Shard));
}

void UCRGlassDamageComponent::RestorePanelShards(FCRGlassPanel& Panel)
{
    for (FCRGlassShardPart& ShardPart : Panel.Shards)
    {
        UPrimitiveComponent* Shard = ShardPart.ShardComponent.Get();
        if (!IsValid(Shard))
        {
            continue;
        }

        const TWeakObjectPtr<UPrimitiveComponent> ShardKey(Shard);
        if (FTimerHandle* ExistingTimer = ShardCleanupTimers.Find(ShardKey))
        {
            if (GetWorld())
            {
                GetWorld()->GetTimerManager().ClearTimer(*ExistingTimer);
            }
            ShardCleanupTimers.Remove(ShardKey);
        }

        Shard->SetSimulatePhysics(false);
        Shard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shard->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

        if (USceneComponent* OriginalParent = ShardPart.OriginalAttachParent.Get())
        {
            Shard->AttachToComponent(
                OriginalParent, FAttachmentTransformRules::KeepWorldTransform);
            Shard->SetRelativeTransform(ShardPart.OriginalRelativeTransform);
        }
        else
        {
            Shard->SetWorldTransform(ShardPart.OriginalWorldTransform);
        }

        Shard->SetVisibility(false, true);
    }
}

bool UCRGlassDamageComponent::RepairGlass(FName GlassId)
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        if (Panel.GlassId != GlassId || !IsValid(Panel.GlassComponent))
        {
            continue;
        }

        RestorePanelShards(Panel);
        Panel.State = ECRGlassState::Intact;
        Panel.GlassComponent->SetVisibility(true, true);
        Panel.GlassComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        OnGlassStateChanged.Broadcast(Panel.GlassId, Panel.State);
        return true;
    }

    return false;
}

void UCRGlassDamageComponent::RepairAllGlass()
{
    for (FCRGlassPanel& Panel : GlassPanels)
    {
        RepairGlass(Panel.GlassId);
    }
}

void UCRGlassDamageComponent::ClearShardCleanupTimers()
{
    if (GetWorld())
    {
        for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, FTimerHandle>& Entry
            : ShardCleanupTimers)
        {
            GetWorld()->GetTimerManager().ClearTimer(Entry.Value);
        }
    }

    ShardCleanupTimers.Empty();
}
