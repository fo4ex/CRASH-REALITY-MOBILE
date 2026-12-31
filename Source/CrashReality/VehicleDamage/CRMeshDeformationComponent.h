#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRMeshDeformationComponent.generated.h"

class UProceduralMeshComponent;

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRMeshDeformationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCRMeshDeformationComponent();

    UFUNCTION(BlueprintCallable, Category="Vehicle|Deformation")
    bool BuildDeformableSection(const TArray<FVector>& Vertices,
        const TArray<int32>& Triangles, const TArray<FVector>& Normals,
        const TArray<FVector2D>& UV0);

    UFUNCTION(BlueprintCallable, Category="Vehicle|Deformation")
    void ApplyDent(FVector WorldImpactPoint, float Radius, float Depth);

    UFUNCTION(BlueprintCallable, Category="Vehicle|Deformation")
    void ApplyBend(FVector WorldImpactPoint, FVector WorldBendDirection,
        float Radius, float MaxDisplacement);

    UFUNCTION(BlueprintCallable, Category="Vehicle|Deformation")
    void ResetDeformation();

    UFUNCTION(BlueprintPure, Category="Vehicle|Deformation")
    UProceduralMeshComponent* GetDeformableMesh() const { return DeformableMesh; }

protected:
    virtual void OnRegister() override;

private:
    void UpdateDeformedMesh();

    UPROPERTY(Transient)
    TObjectPtr<UProceduralMeshComponent> DeformableMesh;

    TArray<FVector> OriginalVertices;
    TArray<FVector> DeformedVertices;
    TArray<FVector> AccumulatedOffsets;
    TArray<int32> CachedTriangles;
    TArray<FVector> CachedNormals;
    TArray<FVector2D> CachedUV0;
};
