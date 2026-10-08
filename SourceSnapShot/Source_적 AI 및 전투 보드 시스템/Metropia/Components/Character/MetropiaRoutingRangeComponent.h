#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaRoutingRangeComponent.generated.h"

class UDecalComponent;
class UMaterialInterface;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaRoutingRangeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaRoutingRangeComponent();

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UFUNCTION(BlueprintPure, Category="Routing Range")
	float GetRoutingRange() const { return RoutingRange; }

	UFUNCTION(BlueprintCallable, Category="Routing Range")
	void SetRoutingRange(float InRoutingRange);

	UFUNCTION(BlueprintPure, Category="Routing Range")
	bool IsActorInRoutingRange(const AActor* TargetActor) const;

	UFUNCTION(BlueprintPure, Category="Routing Range")
	bool IsLocationInRoutingRange(const FVector& TargetLocation) const;

	UFUNCTION(BlueprintCallable, Category="Routing Range")
	void RefreshRangeDecal();

private:
	void CreateRangeDecal();
	FVector GetDecalRelativeLocation() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range", meta=(AllowPrivateAccess="true", ClampMin="0.0", UIMin="0.0"))
	float RoutingRange = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	bool bShowRangeDecal = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> RangeDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true", ClampMin="1.0", UIMin="1.0"))
	float DecalProjectionDepth = 128.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	float DecalHeightOffset = 4.f;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> RangeDecalComponent = nullptr;
};
