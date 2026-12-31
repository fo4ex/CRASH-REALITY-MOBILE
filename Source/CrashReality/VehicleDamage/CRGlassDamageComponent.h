#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CRGlassDamageComponent.generated.h"

class UPrimitiveComponent;

UENUM(BlueprintType)
enum class ECRGlassState : uint8 { Intact, Cracked, Shattered };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCRGlassStateChanged, FName, GlassId, ECRGlassState, State);

USTRUCT(BlueprintType)
struct FCRGlassPanel
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass") FName GlassId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass") TObjectPtr<UPrimitiveComponent> GlassComponent = nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass", meta=(ClampMin="0.0")) float CrackImpulseThreshold = 18000.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass", meta=(ClampMin="0.0")) float ShatterImpulseThreshold = 65000.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Glass") ECRGlassState State = ECRGlassState::Intact;
};

UCLASS(ClassGroup=(CrashReality), meta=(BlueprintSpawnableComponent))
class CRASHREALITY_API UCRGlassDamageComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UCRGlassDamageComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Glass") TArray<FCRGlassPanel> GlassPanels;
    UPROPERTY(BlueprintAssignable, Category="Glass") FCRGlassStateChanged OnGlassStateChanged;
    UFUNCTION(BlueprintCallable, Category="Glass") bool SetGlassState(FName GlassId, ECRGlassState NewState);
    UFUNCTION(BlueprintCallable, Category="Glass") void RepairAllGlass();
protected:
    virtual void BeginPlay() override;
private:
    UFUNCTION() void HandleComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
};
