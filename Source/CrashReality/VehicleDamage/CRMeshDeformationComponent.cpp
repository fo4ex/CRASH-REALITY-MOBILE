#include "VehicleDamage/CRMeshDeformationComponent.h"

#include "Components/SceneComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/Actor.h"

UCRMeshDeformationComponent::UCRMeshDeformationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCRMeshDeformationComponent::OnRegister()
{
    Super::OnRegister();

    if (!DeformableMesh && GetOwner())
    {
        DeformableMesh = NewObject<UProceduralMeshComponent>(
            GetOwner(), TEXT("CRDeformablePart"));
        if (USceneComponent* Root = GetOwner()->GetRootComponent())
        {
            DeformableMesh->SetupAttachment(Root);
        }

        DeformableMesh->RegisterComponent();
        DeformableMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
}

bool UCRMeshDeformationComponent::BuildDeformableSection(
    const TArray<FVector>& Vertices,
    const TArray<int32>& Triangles,
    const TArray<FVector>& Normals,
    const TArray<FVector2D>& UV0)
{
    if (!DeformableMesh || Vertices.Num() < 3
        || Triangles.Num() < 3 || Triangles.Num() % 3 != 0)
    {
        return false;
    }

    for (int32 Index : Triangles)
    {
        if (!Vertices.IsValidIndex(Index))
        {
            return false;
        }
    }

    OriginalVertices = Vertices;
    DeformedVertices = Vertices;
    AccumulatedOffsets.Init(FVector::ZeroVector, Vertices.Num());
    CachedTriangles = Triangles;
    CachedUV0 = UV0;
    CachedNormals = Normals;

    if (CachedNormals.Num() != Vertices.Num())
    {
        CachedNormals.Init(FVector::UpVector, Vertices.Num());
    }
    if (CachedUV0.Num() != Vertices.Num())
    {
        CachedUV0.Init(FVector2D::ZeroVector, Vertices.Num());
    }

    TArray<FLinearColor> Colors;
    Colors.Init(FLinearColor::White, Vertices.Num());

    TArray<FProcMeshTangent> Tangents;
    Tangents.Init(FProcMeshTangent(1.0f, 0.0f, 0.0f), Vertices.Num());

    DeformableMesh->ClearAllMeshSections();
    DeformableMesh->CreateMeshSection_LinearColor(
        0, DeformedVertices, CachedTriangles, CachedNormals, CachedUV0,
        TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(),
        Colors, Tangents, true);

    return true;
}

void UCRMeshDeformationComponent::ApplyDent(
    FVector WorldImpactPoint, float Radius, float Depth)
{
    if (!DeformableMesh || OriginalVertices.IsEmpty()
        || Radius <= KINDA_SMALL_NUMBER || Depth <= 0.0f)
    {
        return;
    }

    const FVector LocalImpact =
        DeformableMesh->GetComponentTransform().InverseTransformPosition(WorldImpactPoint);
    const float SafeRadius = FMath::Max(Radius, 1.0f);

    for (int32 Index = 0; Index < OriginalVertices.Num(); ++Index)
    {
        const float Distance = FVector::Dist(OriginalVertices[Index], LocalImpact);
        if (Distance >= SafeRadius)
        {
            continue;
        }

        const float Falloff = 1.0f - Distance / SafeRadius;
        const float SmoothFalloff = Falloff * Falloff * (3.0f - 2.0f * Falloff);
        const FVector Normal = CachedNormals[Index].GetSafeNormal();
        AccumulatedOffsets[Index] -= Normal * (Depth * SmoothFalloff);
    }

    UpdateDeformedMesh();
}

void UCRMeshDeformationComponent::ApplyBend(
    FVector WorldImpactPoint,
    FVector WorldBendDirection,
    float Radius,
    float MaxDisplacement)
{
    if (!DeformableMesh || OriginalVertices.IsEmpty()
        || Radius <= KINDA_SMALL_NUMBER || MaxDisplacement <= 0.0f)
    {
        return;
    }

    const FTransform MeshTransform = DeformableMesh->GetComponentTransform();
    const FVector LocalImpact = MeshTransform.InverseTransformPosition(WorldImpactPoint);
    const FVector SafeWorldDirection = WorldBendDirection.GetSafeNormal();
    const FVector LocalDirection = MeshTransform
        .InverseTransformVectorNoScale(SafeWorldDirection.IsNearlyZero()
            ? FVector::UpVector : SafeWorldDirection)
        .GetSafeNormal();

    const float SafeRadius = FMath::Max(Radius, 1.0f);

    for (int32 Index = 0; Index < OriginalVertices.Num(); ++Index)
    {
        const float Distance = FVector::Dist(OriginalVertices[Index], LocalImpact);
        if (Distance >= SafeRadius)
        {
            continue;
        }

        const float Falloff = 1.0f - Distance / SafeRadius;
        const float SmoothFalloff = Falloff * Falloff * (3.0f - 2.0f * Falloff);
        AccumulatedOffsets[Index] += LocalDirection * (MaxDisplacement * SmoothFalloff);
    }

    UpdateDeformedMesh();
}

void UCRMeshDeformationComponent::UpdateDeformedMesh()
{
    if (!DeformableMesh || OriginalVertices.IsEmpty())
    {
        return;
    }

    DeformedVertices.SetNum(OriginalVertices.Num());
    for (int32 Index = 0; Index < OriginalVertices.Num(); ++Index)
    {
        DeformedVertices[Index] = OriginalVertices[Index] + AccumulatedOffsets[Index];
    }

    TArray<FLinearColor> Colors;
    Colors.Init(FLinearColor::White, DeformedVertices.Num());

    TArray<FProcMeshTangent> Tangents;
    Tangents.Init(FProcMeshTangent(1.0f, 0.0f, 0.0f), DeformedVertices.Num());

    DeformableMesh->UpdateMeshSection_LinearColor(
        0, DeformedVertices, CachedNormals, CachedUV0,
        TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(),
        Colors, Tangents);
}

void UCRMeshDeformationComponent::ResetDeformation()
{
    if (!DeformableMesh || OriginalVertices.IsEmpty())
    {
        return;
    }

    AccumulatedOffsets.Init(FVector::ZeroVector, OriginalVertices.Num());
    UpdateDeformedMesh();
}
