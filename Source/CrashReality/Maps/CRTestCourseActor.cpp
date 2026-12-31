#include "CRTestCourseActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "VehicleDamage/CREnvironmentDestructionComponent.h"
#include "VehicleDamage/CRStructuralDestructionComponent.h"

ACRTestCourseActor::ACRTestCourseActor()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    EnvironmentDestruction =
        CreateDefaultSubobject<UCREnvironmentDestructionComponent>(TEXT("EnvironmentDestruction"));
    StructuralDestruction =
        CreateDefaultSubobject<UCRStructuralDestructionComponent>(TEXT("StructuralDestruction"));
    CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void ACRTestCourseActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ClearGeneratedPieces();
    BuildCourse();
    if (HasActorBegunPlay() && EnvironmentDestruction)
    {
        EnvironmentDestruction->BindDestructibleTargets();
    }
}

void ACRTestCourseActor::ClearGeneratedPieces()
{
    if (EnvironmentDestruction)
    {
        EnvironmentDestruction->Targets.Reset();
    }

    for (UStaticMeshComponent* Piece : GeneratedPieces)
    {
        if (IsValid(Piece))
        {
            Piece->DestroyComponent();
        }
    }
    GeneratedPieces.Reset();
}

UStaticMeshComponent* ACRTestCourseActor::AddBlock(
    const FVector& Location,
    const FVector& Dimensions,
    const FRotator& Rotation,
    const FName& Name,
    bool bMovable)
{
    if (!CubeMesh || !SceneRoot)
    {
        return nullptr;
    }

    UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this, Name);
    if (!Piece)
    {
        return nullptr;
    }

    Piece->SetupAttachment(SceneRoot);
    Piece->SetStaticMesh(CubeMesh);
    Piece->SetRelativeLocation(Location * CourseScale);
    Piece->SetRelativeRotation(Rotation);
    Piece->SetRelativeScale3D((Dimensions * CourseScale) / 100.0f);
    Piece->SetCollisionProfileName(TEXT("BlockAll"));
    Piece->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
    Piece->RegisterComponent();
    GeneratedPieces.Add(Piece);
    return Piece;
}

void ACRTestCourseActor::AddDestructibleBlock(
    const FVector& Location,
    const FVector& Dimensions,
    const FRotator& Rotation,
    const FName& Name,
    float MaximumHealth,
    float ImpulseForFullDamage)
{
    if (!EnvironmentDestruction)
    {
        return;
    }

    UStaticMeshComponent* Main = AddBlock(
        Location, Dimensions, Rotation, Name, true);
    if (!Main)
    {
        return;
    }

    FCREnvironmentDestructibleTarget Target;
    Target.TargetId = Name;
    Target.MainComponent = Main;
    Target.MaximumHealth = FMath::Max(1.0f, MaximumHealth);
    Target.CurrentHealth = Target.MaximumHealth;
    Target.ImpulseForFullDamage = FMath::Max(1.0f, ImpulseForFullDamage);
    Target.FragmentLifetimeSeconds = 10.0f;
    Target.FragmentImpulseScale = 0.7f;
    Target.RadialFragmentImpulse = 14000.0f;
    Target.FragmentAngularImpulse = 7000.0f;

    const FVector FragmentDimensions = Dimensions * 0.5f;
    int32 FragmentIndex = 0;

    // Eight pre-authored cube chunks approximate a simple breakable prop.
    for (int32 X = 0; X < 2; ++X)
    {
        for (int32 Y = 0; Y < 2; ++Y)
        {
            for (int32 Z = 0; Z < 2; ++Z)
            {
                const FVector LocalOffset(
                    (X == 0 ? -0.25f : 0.25f) * Dimensions.X,
                    (Y == 0 ? -0.25f : 0.25f) * Dimensions.Y,
                    (Z == 0 ? -0.25f : 0.25f) * Dimensions.Z);

                const FVector FragmentLocation =
                    Location + Rotation.RotateVector(LocalOffset);

                const FName FragmentName(*FString::Printf(
                    TEXT("%s_Fragment_%d"), *Name.ToString(), FragmentIndex++));

                UStaticMeshComponent* Fragment = AddBlock(
                    FragmentLocation, FragmentDimensions, Rotation,
                    FragmentName, true);

                if (Fragment)
                {
                    Fragment->SetVisibility(false, true);
                    Fragment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Fragment->SetSimulatePhysics(false);

                    FCREnvironmentFragment FragmentEntry;
                    FragmentEntry.Component = Fragment;
                    Target.Fragments.Add(FragmentEntry);
                }
            }
        }
    }

    EnvironmentDestruction->Targets.Add(MoveTemp(Target));
}

void ACRTestCourseActor::AddPerimeter(float HalfX, float HalfY, float WallHeight)
{
    constexpr float WallThickness = 60.0f;
    AddBlock(FVector(0, -HalfY, WallHeight * 0.5f),
             FVector(HalfX * 2, WallThickness, WallHeight), FRotator::ZeroRotator, TEXT("NorthBarrier"));
    AddBlock(FVector(0, HalfY, WallHeight * 0.5f),
             FVector(HalfX * 2, WallThickness, WallHeight), FRotator::ZeroRotator, TEXT("SouthBarrier"));
    AddBlock(FVector(-HalfX, 0, WallHeight * 0.5f),
             FVector(WallThickness, HalfY * 2, WallHeight), FRotator::ZeroRotator, TEXT("WestBarrier"));
    AddBlock(FVector(HalfX, 0, WallHeight * 0.5f),
             FVector(WallThickness, HalfY * 2, WallHeight), FRotator::ZeroRotator, TEXT("EastBarrier"));
}

void ACRTestCourseActor::BuildCourse()
{
    AddBlock(FVector(0, 0, -50), FVector(26000, 22000, 100),
             FRotator::ZeroRotator, TEXT("CourseGround"));

    switch (Layout)
    {
    case ECRCourseLayout::Laboratory:
        AddPerimeter(12000, 10000, 500);
        AddBlock(FVector(-4500, 0, 450), FVector(350, 9000, 900), FRotator::ZeroRotator, TEXT("OffsetWallA"));
        AddBlock(FVector(2500, 0, 450), FVector(350, 9000, 900), FRotator::ZeroRotator, TEXT("OffsetWallB"));
        AddBlock(FVector(6500, -2500, 500), FVector(5000, 5000, 1000), FRotator(0, 15, 0), TEXT("RigidBarrier"));
        AddDestructibleBlock(FVector(-8000, -5500, 180), FVector(700, 700, 360),
            FRotator::ZeroRotator, TEXT("BreakableLabCrate"), 90.0f, 70000.0f);
        break;

    case ECRCourseLayout::ConstructionSite:
        AddPerimeter(12000, 10000, 450);
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const float X = -7000.0f + Index * 3300.0f;
            AddBlock(FVector(X, -2500, 350), FVector(1800, 1800, 700), FRotator::ZeroRotator, FName(*FString::Printf(TEXT("ConcreteStack_%d"), Index)));
        }
        AddBlock(FVector(2500, 3500, 650), FVector(5000, 500, 1300), FRotator(0, 12, 0), TEXT("ConstructionBeam"));
        AddDestructibleBlock(FVector(-4500, 4500, 500), FVector(1800, 1800, 1000),
            FRotator::ZeroRotator, TEXT("WorksiteObstacle"), 160.0f, 95000.0f);
        break;

    case ECRCourseLayout::IndustrialYard:
        AddPerimeter(12000, 10000, 500);
        for (int32 Index = 0; Index < 6; ++Index)
        {
            AddBlock(FVector(-7000 + Index * 2600, 0, 450), FVector(1200, 1800, 900),
                     FRotator::ZeroRotator, FName(*FString::Printf(TEXT("PalletBlock_%d"), Index)));
        }
        AddBlock(FVector(0, 6500, 600), FVector(9000, 700, 1200), FRotator::ZeroRotator, TEXT("LoadingDock"));
        AddDestructibleBlock(FVector(7000, -6000, 450), FVector(1500, 1200, 900),
            FRotator(0, 10, 0), TEXT("BreakablePalletStack"), 120.0f, 85000.0f);
        break;

    case ECRCourseLayout::MountainPass:
        AddPerimeter(12000, 10000, 350);
        AddBlock(FVector(-5500, 0, 500), FVector(500, 14000, 1000), FRotator::ZeroRotator, TEXT("RockFaceLeft"));
        AddBlock(FVector(5500, 0, 500), FVector(500, 14000, 1000), FRotator::ZeroRotator, TEXT("RockFaceRight"));
        AddBlock(FVector(0, -3500, 250), FVector(7000, 500, 500), FRotator(0, 8, 0), TEXT("Roadblock"));
        AddDestructibleBlock(FVector(0, 5000, 300), FVector(900, 900, 600),
            FRotator(0, 18, 0), TEXT("BreakableRock"), 180.0f, 110000.0f);
        break;

    case ECRCourseLayout::DesertProvingGround:
        AddPerimeter(12000, 10000, 350);
        for (int32 Index = 0; Index < 4; ++Index)
        {
            AddBlock(FVector(-6000 + Index * 4000, 3500, 180), FVector(2200, 1200, 360),
                     FRotator(0, Index * 9.0f, 0), FName(*FString::Printf(TEXT("TestHump_%d"), Index)));
        }
        AddBlock(FVector(0, -4500, 400), FVector(9000, 700, 800), FRotator::ZeroRotator, TEXT("ImpactWall"));
        AddDestructibleBlock(FVector(7000, 0, 250), FVector(1400, 500, 500),
            FRotator::ZeroRotator, TEXT("BreakableSafetyBarrier"), 120.0f, 85000.0f);
        break;

    case ECRCourseLayout::UrbanDistrict:
        AddPerimeter(12000, 10000, 450);
        for (int32 X = -1; X <= 1; ++X)
        {
            for (int32 Y = -1; Y <= 1; ++Y)
            {
                if (X == 0 && Y == 0) continue;
                AddBlock(FVector(X * 6500.0f, Y * 5000.0f, 600),
                         FVector(2600, 2200, 1200), FRotator::ZeroRotator,
                         FName(*FString::Printf(TEXT("Building_%d_%d"), X, Y)));
            }
        }
        AddBlock(FVector(0, 0, 300), FVector(12000, 700, 600), FRotator::ZeroRotator, TEXT("CentralDivider"));
        AddDestructibleBlock(FVector(0, 7600, 180), FVector(1400, 350, 360),
            FRotator::ZeroRotator, TEXT("BreakableStreetBarrier"), 110.0f, 80000.0f);
        break;
    }
}
