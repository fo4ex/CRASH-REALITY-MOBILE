#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CRTestCourseActor.generated.h"

class UCREnvironmentDestructionComponent;
class UCRStructuralDestructionComponent;

UENUM(BlueprintType)
enum class ECRCourseLayout : uint8
{
    Laboratory,
    ConstructionSite,
    IndustrialYard,
    MountainPass,
    DesertProvingGround,
    UrbanDistrict
};

/**
 * Runtime greybox course builder. Creates collision-enabled blockout geometry
 * from Engine basic shapes, including one sample destructible prop per layout.
 */
UCLASS()
class CRASHREALITY_API ACRTestCourseActor : public AActor
{
    GENERATED_BODY()

public:
    ACRTestCourseActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Course")
    ECRCourseLayout Layout = ECRCourseLayout::Laboratory;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crash Reality|Course", meta=(ClampMin="1.0"))
    float CourseScale = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Course")
    TObjectPtr<UCREnvironmentDestructionComponent> EnvironmentDestruction;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crash Reality|Course")
    TObjectPtr<UCRStructuralDestructionComponent> StructuralDestruction;

protected:
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY()
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> GeneratedPieces;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    void ClearGeneratedPieces();
    UStaticMeshComponent* AddBlock(const FVector& Location, const FVector& Dimensions,
        const FRotator& Rotation, const FName& Name, bool bMovable = false);
    void AddDestructibleBlock(const FVector& Location, const FVector& Dimensions,
        const FRotator& Rotation, const FName& Name,
        float MaximumHealth = 100.0f, float ImpulseForFullDamage = 80000.0f);
    void BuildCourse();
    void AddPerimeter(float HalfX, float HalfY, float WallHeight);
};
