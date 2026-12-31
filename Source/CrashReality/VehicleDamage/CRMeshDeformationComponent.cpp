#include "VehicleDamage/CRMeshDeformationComponent.h"
#include "Components/SceneComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/Actor.h"

UCRMeshDeformationComponent::UCRMeshDeformationComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UCRMeshDeformationComponent::OnRegister()
{
    Super::OnRegister();
    if (!DeformableMesh && GetOwner())
    {
        DeformableMesh = NewObject<UProceduralMeshComponent>(GetOwner(), TEXT("CRDeformableBody"));
        if (USceneComponent* Root = GetOwner()->GetRootComponent()) DeformableMesh->SetupAttachment(Root);
        DeformableMesh->RegisterComponent();
        DeformableMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
}

bool UCRMeshDeformationComponent::BuildDeformableSection(const TArray<FVector>& Vertices, const TArray<int32>& Triangles, const TArray<FVector>& Normals, const TArray<FVector2D>& UV0)
{
    if (!DeformableMesh || Vertices.Num() < 3 || Triangles.Num() < 3 || Triangles.Num() % 3 != 0) return false;
    for (int32 Index : Triangles) if (!Vertices.IsValidIndex(Index)) return false;
    OriginalVertices = Vertices;
    DeformedVertices = Vertices;
    CachedTriangles = Triangles;
    CachedUV0 = UV0;
    CachedNormals = Normals;
    if (CachedNormals.Num() != Vertices.Num()) CachedNormals.Init(FVector::UpVector, Vertices.Num());
    if (CachedUV0.Num() != Vertices.Num()) CachedUV0.Init(FVector2D::ZeroVector, Vertices.Num());
    TArray<FLinearColor> Colors; Colors.Init(FLinearColor::White, Vertices.Num());
    TArray<FProcMeshTangent> Tangents; Tangents.Init(FProcMeshTangent(1.0f, 0.0f, 0.0f), Vertices.Num());
    DeformableMesh->ClearAllMeshSections();
    DeformableMesh->CreateMeshSection_LinearColor(0, DeformedVertices, CachedTriangles, CachedNormals, CachedUV0, TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(), Colors, Tangents, true);
    return true;
}

void UCRMeshDeformationComponent::ApplyDent(FVector WorldImpactPoint, float Radius, float Depth)
{
    if (!DeformableMesh || OriginalVertices.IsEmpty() || Radius <= KINDA_SMALL_NUMBER || Depth <= 0.0f) return;
    const FVector LocalImpact = DeformableMesh->GetComponentTransform().InverseTransformPosition(WorldImpactPoint);
    const float SafeRadius = FMath::Max(Radius, 1.0f);
    for (int32 Index = 0; Index < OriginalVertices.Num(); ++Index)
    {
        const float Distance = FVector::Dist(OriginalVertices[Index], LocalImpact);
        if (Distance >= SafeRadius) continue;
        const float Falloff = 1.0f - Distance / SafeRadius;
        const float SmoothFalloff = Falloff * Falloff * (3.0f - 2.0f * Falloff);
        DeformedVertices[Index] = OriginalVertices[Index] - CachedNormals[Index].GetSafeNormal() * (Depth * SmoothFalloff);
    }
    TArray<FLinearColor> Colors; Colors.Init(FLinearColor::White, DeformedVertices.Num());
    TArray<FProcMeshTangent> Tangents; Tangents.Init(FProcMeshTangent(1.0f, 0.0f, 0.0f), DeformedVertices.Num());
    DeformableMesh->UpdateMeshSection_LinearColor(0, DeformedVertices, CachedNormals, CachedUV0, TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(), Colors, Tangents);
}

void UCRMeshDeformationComponent::ResetDeformation()
{
    if (!DeformableMesh || OriginalVertices.IsEmpty()) return;
    DeformedVertices = OriginalVertices;
    TArray<FLinearColor> Colors; Colors.Init(FLinearColor::White, DeformedVertices.Num());
    TArray<FProcMeshTangent> Tangents; Tangents.Init(FProcMeshTangent(1.0f, 0.0f, 0.0f), DeformedVertices.Num());
    DeformableMesh->UpdateMeshSection_LinearColor(0, DeformedVertices, CachedNormals, CachedUV0, TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(), Colors, Tangents);
}
