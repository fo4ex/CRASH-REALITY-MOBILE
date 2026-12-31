#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CRTestCourseActor.generated.h"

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
 * from Engine basic shapes so designers can test driving before final art.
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
                                   const FRotator& Rotation, const FName& Name);
    void BuildCourse();
    void AddPerimeter(float HalfX, float HalfY, float WallHeight);
};
