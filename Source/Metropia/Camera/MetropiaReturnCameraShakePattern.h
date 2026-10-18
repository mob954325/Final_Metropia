/*
* [261015] KAN-968 쉐이크가 끝나거나 멈출 때 원래 자리로 돌아오는 시간을 정하는 루트 패턴
*/

#pragma once

#include "CoreMinimal.h"
#include "Shakes/CompositeCameraShakePattern.h"
#include "MetropiaReturnCameraShakePattern.generated.h"

/**
 * @brief 자식 패턴들을 합성하고, 끝날 때 원래 좌표로 "돌아오는 데 걸리는 시간" 동안 부드럽게 돌아오는 패턴
 * @details
 *		엔진 합성 패턴은 자식이 끝나는 순간 그 자식의 오프셋을 그냥 버린다. 자식이 0이 아닌 곳에서
 *		끝나면(블렌드 아웃 0인 파형, 즉시 정지한 루프) 카메라가 원래 자리로 "툭" 돌아간다.
 *
 *		이 패턴은 자식들이 만든 마지막 오프셋을 기억했다가, 자식이 다 끝나거나 StopShake(false)가 오면
 *		그 오프셋에서 0까지 ReturnTime 동안 줄여 준다. 처음엔 빠르게, 끝에선 천천히 안착한다.
 *
 *		기존 합성 패턴을 상속하므로 Child Patterns 목록과 BP 애셋 데이터는 그대로 쓴다.
 *		돌아오는 시간은 쉐이크 BP Class Defaults 맨 위 "돌아오는 데 걸리는 시간"에서 읽는다. 0이면 예전 동작과 같다.
 */
UCLASS(meta=(DisplayName="Metropia Return Shake Pattern"))
class METROPIA_API UMetropiaReturnCameraShakePattern : public UCompositeCameraShakePattern
{
	GENERATED_BODY()

public:
	/**
	 * 복귀를 시작한 지 Elapsed초 지났을 때 남은 오프셋 비율(1 → 0). 월드 없이 테스트한다.
	 * ease-out(처음 빠르고 끝에서 천천히)이다. ReturnTime이 0 이하면 바로 0.
	 */
	static float ComputeReturnWeight(float Elapsed, float InReturnTime);

protected:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;

private:
	/**
	 * 자식 하나의 복귀 상태. 자식마다 따로 둔다.
	 * 길이가 다른 자식(짧은 파형 + 긴 밀기)이 섞이면, 먼저 끝난 자식의 오프셋이 그 순간 사라져 "툭"이 생긴다.
	 */
	struct FChildReturnState
	{
		FVector LocationOffset = FVector::ZeroVector;
		FRotator RotationOffset = FRotator::ZeroRotator;
		float FOVOffset = 0.f;
		float Elapsed = 0.f;
		bool bReturning = false;
		bool bDone = false;
	};

	void BeginChildReturn(FChildReturnState& State) const;

	// 돌아오는 시간은 패턴이 아니라 쉐이크 맨 위 "돌아오는 데 걸리는 시간" 한 칸에서 읽는다(UMetropiaCameraShake).
	float GetReturnTime() const;

	TArray<FChildReturnState> ChildStates;
	bool bStoppedImmediately = false;
};
