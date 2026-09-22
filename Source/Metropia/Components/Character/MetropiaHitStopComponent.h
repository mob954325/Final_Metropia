/*
* [260908] KAN-590 전투 타격감 - 피격 히트스톱 컴포넌트 신규 작성
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaHitStopComponent.generated.h"

/**
 * @brief 피격당한 액터의 시간을 아주 짧게 늦췄다가 되돌려 타격의 무게를 만드는 컴포넌트
 * @details UMetropiaHitBlurComponent와 동일한 패턴: 값 관리는 컴포넌트가 하고 계산은 정적 순수 함수로 분리한다.
 *          전역 시간(TimeDilation)이 아니라 소유 액터의 CustomTimeDilation만 건드리므로
 *          플레이어 입력과 다른 적은 영향을 받지 않는다.
 *          복구 타이머는 월드 타이머라 CustomTimeDilation의 영향을 받지 않는다. 다만 그 "실제 초"는
 *          전역 시간 배율이 1.0일 때 얘기다. UMetropiaSlowMotionComponent가 돌려놓은 전역 슬로우모션이
 *          같이 걸려 있는 동안에는 월드 타이머 자체가 그 배율만큼 느리게 흐르므로, StopDuration은
 *          겹친 구간에서 전역 배율의 역수만큼(전역 0.25면 최대 4배까지) 늘어진다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaHitStopComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaHitStopComponent();

	// 히트스톱이 걸린 동안 적용할 소유 액터의 시간 배율. 낮을수록 강하게 멈춘다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitStop", meta=(ClampMin="0.01", ClampMax="1.0"))
	float StoppedTimeDilation = 0.05f;

	// 히트스톱 지속 시간(초). 길면 전투가 끊겨 보이므로 짧게 유지한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="HitStop", meta=(ClampMin="0.0"))
	float StopDuration = 0.08f;

	// 피격 시 호출한다. 이미 히트스톱 중이었으면 지속 시간만 갱신하고 배율은 다시 덮어쓰지 않는다.
	UFUNCTION(BlueprintCallable, Category="HitStop")
	void TriggerHitStop();

	// 진행 중인 히트스톱을 즉시 끝내고 시간 배율을 되돌린다. 사망 처리처럼 상태를 확정해야 할 때 쓴다.
	UFUNCTION(BlueprintCallable, Category="HitStop")
	void CancelHitStop();

	// 설정값을 실제 적용 가능한 배율로 정리하는 순수 함수. 0이 들어와 영구 정지가 되는 것을 막는다.
	static float SanitizeTimeDilation(float InTimeDilation);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RestoreTimeDilation();

	FTimerHandle HitStopTimerHandle;

	// 히트스톱 진입 직전의 배율. 중첩 피격 시 이 값을 덮어쓰지 않아야 원래 속도로 정확히 돌아간다.
	float CachedTimeDilation = 1.0f;

	bool bHitStopActive = false;
};
