#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaBloodDecalSubsystem.generated.h"

class UDecalComponent;

/**
 * @brief 혈흔 바닥 데칼을 스폰하고 전역 개수를 제한하는 서브시스템
 * @details 탄착 위치 아래로 라인트레이스해 바닥을 찾고 데칼을 스폰한다.
 *			동시 존재 개수가 설정값을 넘으면 가장 오래된 데칼부터 제거한다(FIFO).
 */
UCLASS()
class METROPIA_API UMetropiaBloodDecalSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 탄착 위치 아래로 라인트레이스해 바닥을 찾고, 데칼을 스폰/등록한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|BloodDecal")
	void RequestGroundDecal(const UObject* WorldContextObject, FVector ImpactLocation);

	// 새 데칼 하나를 추가했을 때(CurrentCount는 추가 후 개수) 캡을 유지하기 위해 제거해야 할 개수. 순수 함수라 테스트가 쉽다.
	static int32 ComputeEvictionCount(int32 CurrentCount, int32 MaxConcurrentDecals);

private:
	// 스폰 순서를 보장하는 FIFO 큐. 개수 초과 시 가장 오래된 것부터 즉시 제거.
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UDecalComponent>> ActiveDecals;
};
