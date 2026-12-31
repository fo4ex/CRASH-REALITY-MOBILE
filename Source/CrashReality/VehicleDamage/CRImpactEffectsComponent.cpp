#include "VehicleDamage/CRImpactEffectsComponent.h"

#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

UCRImpactEffectsComponent::UCRImpactEffectsComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRImpactEffectsComponent::BeginPlay()
{
    Super::BeginPlay();
    BindImpactSources();
}

void UCRImpactEffectsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (UPrimitiveComponent* Component : BoundImpactSources)
    {
        if (IsValid(Component))
        {
            Component->OnComponentHit.RemoveDynamic(
                this, &UCRImpactEffectsComponent::HandleComponentHit);
        }
    }

    BoundImpactSources.Empty();
    LastImpactTimes.Empty();
    TireTrackLastPoints.Empty();
    Super::EndPlay(EndPlayReason);
}

void UCRImpactEffectsComponent::BindImpactSources()
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    TArray<UPrimitiveComponent*> Sources;
    if (ImpactSources.IsEmpty())
    {
        Owner->GetComponents<UPrimitiveComponent>(Sources);
    }
    else
    {
        for (UPrimitiveComponent* Source : ImpactSources)
        {
            if (IsValid(Source))
            {
                Sources.AddUnique(Source);
            }
        }
    }

    for (UPrimitiveComponent* Component : Sources)
    {
        if (!IsValid(Component) || BoundImpactSources.Contains(Component))
        {
            continue;
        }

        Component->SetNotifyRigidBodyCollision(true);
        Component->OnComponentHit.AddUniqueDynamic(
            this, &UCRImpactEffectsComponent::HandleComponentHit);
        BoundImpactSources.Add(Component);
    }
}

void UCRImpactEffectsComponent::HandleComponentHit(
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

    const float ImpulseMagnitude = NormalImpulse.Size();
    if (ImpulseMagnitude < MinimumEffectImpulse)
    {
        return;
    }

    const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    const TWeakObjectPtr<UPrimitiveComponent> Key(HitComponent);
    if (const float* LastTime = LastImpactTimes.Find(Key))
    {
        if (Now - *LastTime < PerComponentImpactCooldown)
        {
            return;
        }
    }
    LastImpactTimes.Add(Key, Now);

    SpawnImpactFeedback(HitComponent, ImpulseMagnitude, Hit);
}

void UCRImpactEffectsComponent::SpawnImpactFeedback(
    UPrimitiveComponent* HitComponent,
    float ImpulseMagnitude,
    const FHitResult& Hit)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const FVector ImpactPoint = Hit.ImpactPoint;
    const FVector ImpactNormal = Hit.ImpactNormal.GetSafeNormal();
    const FRotator EffectRotation = ImpactNormal.IsNearlyZero()
        ? FRotator::ZeroRotator : ImpactNormal.Rotation();

    if (DustEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, DustEffect, ImpactPoint, EffectRotation);
    }

    if (ImpulseMagnitude >= SparkImpulseThreshold && SparkEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, SparkEffect, ImpactPoint, EffectRotation);
    }

    if (ImpulseMagnitude >= HeavyImpactImpulseThreshold && HeavySmokeEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, HeavySmokeEffect, ImpactPoint, EffectRotation);
    }

    if (ImpactSound)
    {
        const float SoundScale = FMath::Clamp(
            ImpulseMagnitude / FMath::Max(1.0f, HeavyImpactImpulseThreshold),
            0.25f, 1.35f);
        UGameplayStatics::PlaySoundAtLocation(
            this, ImpactSound, ImpactPoint, SoundScale * ImpactSoundBaseVolume);
    }

    if (ImpactDecalMaterial && !ImpactNormal.IsNearlyZero())
    {
        UGameplayStatics::SpawnDecalAtLocation(
            this,
            ImpactDecalMaterial,
            ImpactDecalSize,
            ImpactPoint,
            ImpactNormal.Rotation(),
            ImpactDecalLifetime);
    }

    if (bEnableEnvironmentImpulse
        && ImpulseMagnitude >= EnvironmentImpulseThreshold
        && EnvironmentImpulseRadiusCm > 0.0f
        && EnvironmentRadialImpulseStrength > 0.0f)
    {
        const float Severity = FMath::Clamp(
            ImpulseMagnitude / FMath::Max(1.0f, HeavyImpactImpulseThreshold),
            0.25f, 2.0f);

        ApplyEnvironmentImpulse(
            ImpactPoint,
            EnvironmentImpulseRadiusCm,
            EnvironmentRadialImpulseStrength * Severity);
    }

    OnImpactFeedback.Broadcast(
        HitComponent, ImpulseMagnitude, ImpactPoint, ImpactNormal);
}

void UCRImpactEffectsComponent::ApplyEnvironmentImpulse(
    FVector Origin, float Radius, float Strength)
{
    UWorld* World = GetWorld();
    if (!World || Radius <= 0.0f || Strength <= 0.0f)
    {
        return;
    }

    FCollisionObjectQueryParams ObjectTypes;
    ObjectTypes.AddObjectTypesToQuery(ECC_PhysicsBody);

    FCollisionQueryParams QueryParams(
        SCENE_QUERY_STAT(CRImpactEnvironmentImpulse), false, GetOwner());

    TArray<FOverlapResult> Overlaps;
    World->OverlapMultiByObjectType(
        Overlaps,
        Origin,
        FQuat::Identity,
        ObjectTypes,
        FCollisionShape::MakeSphere(Radius),
        QueryParams);

    TSet<TWeakObjectPtr<AActor>> AffectedActors;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        UPrimitiveComponent* Primitive = Overlap.GetComponent();
        AActor* HitActor = Overlap.GetActor();

        if (!IsValid(Primitive) || !IsValid(HitActor)
            || HitActor == GetOwner()
            || AffectedActors.Contains(HitActor)
            || !Primitive->IsSimulatingPhysics())
        {
            continue;
        }

        AffectedActors.Add(HitActor);
        Primitive->AddRadialImpulse(
            Origin, Radius, Strength, ERadialImpulseFalloff::RIF_Linear, true);
    }
}

bool UCRImpactEffectsComponent::AddTireMarkPoint(
    FName WheelId,
    FVector WorldPosition,
    FVector SurfaceNormal,
    float WidthCm)
{
    if (WheelId.IsNone() || !TireMarkMaterial)
    {
        return false;
    }

    const FVector Normal = SurfaceNormal.GetSafeNormal();
    if (Normal.IsNearlyZero())
    {
        return false;
    }

    const FVector* PreviousPoint = TireTrackLastPoints.Find(WheelId);
    if (!PreviousPoint)
    {
        TireTrackLastPoints.Add(WheelId, WorldPosition);
        return false;
    }

    const FVector Start = *PreviousPoint;
    const FVector Delta = WorldPosition - Start;
    const float SegmentLength = Delta.Size();

    if (SegmentLength < TireMarkSegmentMinDistanceCm)
    {
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    const FVector Direction = Delta.GetSafeNormal();
    const FRotator DecalRotation =
        FRotationMatrix::MakeFromXZ(Normal, Direction).Rotator();

    const float SafeWidth = WidthCm > 0.0f ? WidthCm : TireMarkWidthCm;
    const FVector DecalSize(
        5.0f,
        FMath::Max(1.0f, SafeWidth * 0.5f),
        FMath::Max(1.0f, SegmentLength * 0.6f));

    UGameplayStatics::SpawnDecalAtLocation(
        this,
        TireMarkMaterial,
        DecalSize,
        (Start + WorldPosition) * 0.5f,
        DecalRotation,
        TireMarkLifetimeSeconds);

    TireTrackLastPoints.Add(WheelId, WorldPosition);
    return true;
}

void UCRImpactEffectsComponent::ClearTireTrack(FName WheelId)
{
    TireTrackLastPoints.Remove(WheelId);
}

void UCRImpactEffectsComponent::ClearAllTireTracks()
{
    TireTrackLastPoints.Empty();
}
