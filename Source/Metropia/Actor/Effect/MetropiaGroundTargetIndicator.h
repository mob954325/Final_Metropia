#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaGroundTargetIndicator.generated.h"

class UDecalComponent;
class UMaterialInterface;

/**
 * @brief 스킬을 쓸 바닥 위치를 보여주는 원형 데칼. ( KAN-720 )
 * @authors : 이창진
 *
 * @details UMetropiaRoutingRangeComponent가 이미 데칼로 사거리를 그리고 있어 그 방식을 따랐다.
 *          투사 깊이를 넉넉히 줘야 경사와 계단에서도 원이 끊기지 않는다.
 */
UCLASS()
class METROPIA_API AMetropiaGroundTargetIndicator : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaGroundTargetIndicator();

	// 원 반지름(cm). 데칼 크기를 여기에 맞춘다.
	UFUNCTION(BlueprintCallable, Category="GroundTarget")
	void SetTargetRadius(float InRadius);

	// 매 틱 어빌리티가 커서 위치로 부른다.
	UFUNCTION(BlueprintCallable, Category="GroundTarget")
	void UpdateTargetLocation(const FVector& InLocation);

	// BP에서 MI_GroundTargetCircle을 넣는다.
	UPROPERTY(EditDefaultsOnly, Category="GroundTarget")
	TObjectPtr<UMaterialInterface> CircleMaterial = nullptr;

	/**
	 * 데칼이 바닥을 뚫고 내려가는 깊이(cm).
	 * 경사나 계단에서 원이 잘리지 않도록 넉넉히 둔다.
	 */
	UPROPERTY(EditDefaultsOnly, Category="GroundTarget", meta=(ClampMin="1.0"))
	float ProjectionDepth = 512.f;

private:
	UPROPERTY(VisibleAnywhere, Category="GroundTarget")
	TObjectPtr<UDecalComponent> DecalComponent = nullptr;
};
