/*
* [260908] KAN-603 에임 반대 방향으로 밀리는 카메라 쉐이크 신규 작성
*/

#pragma once

#include "CoreMinimal.h"
#include "MetropiaCameraShake.h"
#include "MetropiaFireCameraShake.generated.h"

/**
 * @brief 로컬 +X 방향으로 한 번 밀었다가 감쇠하는 카메라 쉐이크 패턴
 * @details
 *		난수를 전혀 쓰지 않는다. 같은 방향으로 사격하면 항상 같은 흔들림이 나온다.
 *		KAN-603의 "랜덤 방향으로 흔들리는 기능 제거"가 이 성질로 구조적으로 보장된다.
 *
 *		방향은 이 패턴이 정하지 않는다. StartCameraShake에 PlaySpace=UserDefined와
 *		UserPlaySpaceRot을 넘기면 엔진이 로컬 +X를 그 좌표계로 회전시켜 준다.
 *		그래서 패턴은 "얼마나, 어떻게 감쇠하며 밀지"만 알면 된다.
 */
UCLASS(meta=(DisplayName="Metropia Directional Shake Pattern"))
class METROPIA_API UMetropiaDirectionalCameraShakePattern : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	UMetropiaDirectionalCameraShakePattern(const FObjectInitializer& ObjectInitializer);

	// 밀리는 거리(cm). 사격 반동으로 화면이 밀리는 양이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|DirectionalShake", meta=(DisplayName="밀리는 거리 (cm)", ClampMin="0.0"))
	float Amplitude = 12.f;

	// 밀렸다가 원래대로 돌아오기까지 걸리는 시간(초). 쉐이크 맨 위 "돌아오는 데 걸리는 시간"이 0보다 크면 그 값을 쓴다. ( KAN-968 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|DirectionalShake",
		meta=(DisplayName="돌아오는 시간 (맨 위 값이 0일 때만 사용)", ClampMin="0.0"))
	float Duration = 0.18f;

	/**
	 * 경과 시간에 대한 오프셋 배율(0~1)을 구하는 순수 함수. 월드 없이 테스트하기 위해 분리했다.
	 * 시작 즉시 1로 최대치를 주고 지속 시간에 걸쳐 0으로 떨어진다.
	 * 지속 시간이 0 이하면 흔들 시간이 없다는 뜻이므로 0을 돌려준다.
	 */
	static float ComputeOffsetAlpha(float Elapsed, float InDuration);

protected:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;

private:
	// 실제로 돌아오는 데 쓸 시간. 쉐이크의 "돌아오는 데 걸리는 시간"이 있으면 그것, 없으면 Duration.
	float GetEffectiveDuration() const;

	float ElapsedTime = 0.f;
	bool bReachedEnd = false;
};

/**
 * @brief 사격 시 에임 반대 방향으로 화면이 밀리는 카메라 쉐이크
 * @details
 *		루트가 UCompositeCameraShakePattern이고 자식으로 두 패턴을 물고 있다.
 *		역할을 나눈 이유는, 방향만 있으면 조절할 수 있는 값이 진폭과 지속시간뿐이라
 *		흔들림의 결을 다듬을 수 없기 때문이다. ( 260909 : KAN-603 )
 *
 *		- DirectionalPattern: 에임 반대 방향으로 밀어내는 성분. 방향과 세기를 담당한다.
 *		- DetailPattern: 축별 진폭/주파수, 회전, FOV를 만질 수 있는 파형 오실레이터.
 *		  기본 진폭은 0이라 켜지 않으면 기존 동작과 동일하다. 필요한 축만 올려 쓴다.
 *
 *		DetailPattern의 모든 오실레이터는 InitialOffsetType을 Zero로 둔다. 엔진 기본값인
 *		Random을 쓰면 발사마다 위상이 달라져 "랜덤하게 흔들린다"는 원래 문제로 되돌아간다.
 *
 *		두 성분 모두 UCameraShakeBase가 플레이 스페이스 변환을 한 번에 적용하므로,
 *		오실레이터의 축도 사격 방향을 기준으로 정렬된다.
 *
 *		BP 애셋(BP_DirectionalFireCameraShake)을 상속해 만들면 위 값들이 전부
 *		디테일 패널에 열린다. 실제 튜닝은 그 애셋에서 한다.
 */
UCLASS(Blueprintable, meta=(DisplayName="Metropia Directional Camera Shake"))
class METROPIA_API UMetropiaFireCameraShake : public UMetropiaCameraShake
{
	GENERATED_BODY()

public:
	UMetropiaFireCameraShake(const FObjectInitializer& ObjectInitializer);
};
