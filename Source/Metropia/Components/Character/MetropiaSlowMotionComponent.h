/*
 * [260919] KAN-724 저스트 회피 - 전역 슬로우모션 연출 컴포넌트 신규 작성
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaSlowMotionComponent.generated.h"

/**
 * @brief 전역 시간을 잠깐 늦추고, 그 사이 소유자만 빠르게 움직이게 하는 컴포넌트. ( KAN-724 )
 * @authors : 이창진
 *
 * @details UMetropiaHitStopComponent의 형제다. 다른 점은 전역 시간 배율을 건드린다는 것이다.
 *          히트스톱은 소유 액터의 CustomTimeDilation만 바꾸므로 카메라가 멈춘 느낌이 나지 않는다.
 *
 *          두 단계로 간다.
 *            1) FreezeDuration 동안: 전역만 느려진다. 소유자도 같이 느려져 "멈칫"하는 느낌이 난다.
 *            2) TotalDuration까지: 소유자만 EscapeTimeDilation으로 빨라져 혼자 빠져나간다.
 *
 *          타이머를 쓰지 않고 틱으로 진행하며 GetRealTimeSeconds로 잰다. 월드 타이머는
 *          전역 시간 배율의 영향을 받기 때문이다. 전역을 0.25로 두고 0.35초 타이머를 걸면
 *          실제로는 1.4초가 흘러 연출이 네 배 길어진다. 실제 시간으로 재야 설정값이 그대로 산다.
 *          (UMetropiaHitStopComponent의 "월드 타이머는 영향을 받지 않는다"는 주석은
 *           액터 단위 CustomTimeDilation에 대해서만 맞는 말이다.)
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaSlowMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaSlowMotionComponent();

	// 연출 동안 전역 시간이 내려갈 배율. 낮을수록 강하게 멈춘다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="SlowMotion", meta=(ClampMin="0.01", ClampMax="1.0"))
	float SlowedTimeDilation = 0.25f;

	// 소유자까지 같이 멈춰 있는 시간(실제 초). 이 뒤부터 소유자만 빨라진다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="SlowMotion", meta=(ClampMin="0.0"))
	float FreezeDuration = 0.08f;

	// 연출 전체 길이(실제 초). 이 뒤에 전부 원래대로 돌아온다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="SlowMotion", meta=(ClampMin="0.01"))
	float TotalDuration = 0.35f;

	// 빠져나가는 구간에서 소유자에게 줄 배율. 전역보다 빠르게 움직이게 해서 "혼자 빠져나가는" 느낌을
	// 만드는 값일 뿐, 전역이 느려진 만큼을 정확히 상쇄하는 값이 아니다. 상쇄하려면 1 / SlowedTimeDilation이어야
	// 하는데(기본값 0.25 기준 4.0) 실제 기본값은 3.0이라, 결과 체감 속도는 SlowedTimeDilation * EscapeTimeDilation
	// = 0.75배로 정상 속도보다 여전히 느리다. 두 값 사이에 코드로 강제된 관계는 없으므로, 하나를 바꿔도
	// 다른 하나가 따라 바뀌지 않는다 — 필요하면 디자이너가 손으로 같이 조정해야 한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="SlowMotion", meta=(ClampMin="1.0"))
	float EscapeTimeDilation = 3.0f;

	// 연출을 시작한다. 이미 진행 중이면 처음부터 다시 시작한다.
	UFUNCTION(BlueprintCallable, Category="SlowMotion")
	void TriggerSlowMotion();

	// 진행 중인 연출을 즉시 끝내고 전역 배율과 소유자 배율을 되돌린다.
	UFUNCTION(BlueprintCallable, Category="SlowMotion")
	void CancelSlowMotion();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	// --- 월드 없이 테스트하기 위해 분리한 순수 함수들 ---

	// 0이 그대로 들어가면 게임이 영구히 멈춘다. 1을 넘으면 슬로우가 아니라 가속이므로 함께 막는다.
	static float SanitizeTimeDilation(float InTimeDilation);

	/**
	 * 경과 시간에 따라 소유자에게 줄 배율.
	 * 멈칫 구간에서는 1.0(전역만 느림), 빠져나가는 구간에서는 EscapeTimeDilation,
	 * 연출이 끝난 뒤에는 1.0이다.
	 */
	static float ComputeOwnerTimeDilation(float ElapsedSeconds, float FreezeDuration,
		float TotalDuration, float EscapeTimeDilation);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RestoreTimeDilation();

	// 연출이 시작된 실제 시각. 시간 배율과 무관한 값이라야 설정한 초가 그대로 산다.
	float StartRealTimeSeconds = 0.f;

	bool bSlowMotionActive = false;
};
