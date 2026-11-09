/*
* [261106] 벽에 가려진 정도를 MPC_OccludedSilhouette에 매 틱 반영하는 컴포넌트 추가 (가려진 정도에 따라 실루엣 밝기·진하기 변화)
* @date 2026-11-06
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaOccludedSilhouetteComponent.generated.h"

class UMaterialParameterCollection;

/**
 * @brief 카메라에서 본 플레이어 몸이 벽에 얼마나 가려졌는지(0~1)를 MPC에 써 주는 컴포넌트.
 * @details
 *  1. 매 틱 카메라에서 캡슐 안의 표본 점(세로 SampleRows x 가로 SampleColumns)으로 선을 쏴 막힌 비율을 구한다.
 *  2. 비율은 InterpSpeed로 부드럽게 따라가고, MPC_OccludedSilhouette.OccludedAmount에 쓴다.
 *  3. PP_OccludedCharacterSilhouette가 이 값으로 실루엣 밝기와 진하기를 바꾼다. (많이 가려짐 = 어둡고 옅게, 조금 가려짐 = 밝고 진하게)
 *  로컬 플레이어 폰에서만 동작한다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaOccludedSilhouetteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaOccludedSilhouetteComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 지금 쓰고 있는(부드럽게 따라간) 가려진 정도 0~1 */
	UFUNCTION(BlueprintPure, Category="Vision|OccludedSilhouette")
	float GetOccludedAmount() const { return CurrentAmount; }

protected:
	virtual void BeginPlay() override;

	/** 가려진 정도를 쓸 MPC */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette")
	TObjectPtr<UMaterialParameterCollection> Collection;

	/** MPC의 스칼라 파라미터 이름 */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette")
	FName AmountParameterName = TEXT("OccludedAmount");

	/** 세로 표본 수 (발~머리) */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette", meta=(ClampMin="1", ClampMax="9"))
	int32 SampleRows = 5;

	/** 가로 표본 수 (카메라에서 본 좌우) */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette", meta=(ClampMin="1", ClampMax="5"))
	int32 SampleColumns = 3;

	/** 표본을 캡슐 반지름의 몇 배까지 좌우로 벌릴지 */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette", meta=(ClampMin="0.0", ClampMax="1.5"))
	float HorizontalSpread = 0.7f;

	/** 값이 따라가는 속도. 클수록 빠르게 바뀐다. */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette", meta=(ClampMin="0.1"))
	float InterpSpeed = 6.0f;

	/** 벽 판정 채널 */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** 이 두께(cm, 반높이)보다 얇은 수평 판은 가림 판정에서 뺀다. 화면에 안 보이는 천장 판이 선을 막는 것을 피한다. */
	UPROPERTY(EditAnywhere, Category="Vision|OccludedSilhouette", meta=(ClampMin="0.0"))
	float ThinSlabThickness = 10.f;

private:
	float MeasureOccludedRatio() const;
	bool IsPointOccluded(const FVector& From, const FVector& To, FCollisionQueryParams Params) const;

	float CurrentAmount = 0.f;
};
