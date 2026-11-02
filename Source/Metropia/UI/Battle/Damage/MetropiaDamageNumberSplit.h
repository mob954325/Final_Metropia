/*
* [261021] 데미지 숫자 분산 표시 설정 (KAN-1025)
* @date 2026-10-21
*/

#pragma once

#include "CoreMinimal.h"
#include "MetropiaDamageNumberSplit.generated.h"

/**
 * @brief 한 번 적용된 데미지를 화면에 여러 숫자로 나눠 보여 주는 설정. UI 연출 전용이다(실제 데미지는 한 번).
 * @details 각 숫자는 [MinRatio, MaxRatio] x 데미지 범위의 정수이고, 합은 표시 데미지(반올림)와 같다.
 *          비율로 두면 무기 강화나 헤드샷 배율로 데미지가 바뀌어도 같은 느낌으로 나뉜다.
 *          예) 샷건 40 = 3개, 0.25~0.40 -> 10~16 / 미니건 20 = 2개, 0.30~0.70 -> 6~14
 * @author 이창진
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaDamageNumberSplit
{
	GENERATED_BODY()

	// 나눌 개수. 1 이하면 나누지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DamageNumber", meta=(ClampMin="1", ClampMax="8"))
	int32 Count = 1;

	// 범위에 다 담기지 않으면 이 개수까지 늘린다(샷건 3~4개).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DamageNumber", meta=(ClampMin="1", ClampMax="8"))
	int32 MaxCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DamageNumber", meta=(ClampMin="0", ClampMax="1"))
	float MinRatio = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DamageNumber", meta=(ClampMin="0", ClampMax="1"))
	float MaxRatio = 1.f;

	// Runtime identity of one shot's presentation sequence, shared by its pellets.
	UPROPERTY(Transient)
	FGuid ShotPresentationId;

	bool IsSplit() const { return Count > 1; }

	/**
	 * @brief Total을 이 설정대로 무작위로 나눈다. 합은 항상 Total.
	 * @details 각 칸을 하한으로 채운 뒤 남은 값을 상한을 넘지 않게 무작위로 나눠 준다.
	 *          범위로 나눌 수 없으면(데미지가 너무 작음 등) Total 하나를 돌려준다.
	 */
	TArray<int32> Split(int32 Total, FRandomStream& Random) const;
};
