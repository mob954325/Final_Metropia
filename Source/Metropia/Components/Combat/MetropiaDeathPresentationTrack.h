/*
* [261015] KAN-978 사망 연출 시퀀스에서 곡선을 그리는 대상 액터
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaDeathPresentationTrack.generated.h"

/**
 * @brief 사망 연출 Level Sequence(LS_PlayerDeath)에서 "사망 연출" 트랙으로 쓰는 액터
 * @details
 *		게임에 배치하거나 스폰하지 않는다. Sequencer에서 이 액터의 프로퍼티에 키를 찍으면
 *		UCombatDeathEffectController가 그 곡선을 실제 시간으로 읽어 연출에 쓴다(시퀀스를 재생하지 않는다).
 *
 *		값은 모두 "진행도"다. 0 = 죽은 순간의 화면, 1 = 목표값(목표 숫자는 플레이어 컨트롤러의
 *		CombatDeathEffectController에 있다: 목표 FOV, 시야 반경 등). 기본 키는 0초 0 → 1초 1, 평평한 접선.
 *		곡선을 지우면 그 효과는 예전처럼 1초 smoothstep으로 돈다.
 */
UCLASS(NotPlaceable, meta=(DisplayName="Metropia 사망 연출 트랙"))
class METROPIA_API AMetropiaDeathPresentationTrack : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaDeathPresentationTrack();

	// 카메라 줌(FOV가 목표 FOV로 좁혀지는 정도).
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="줌", ClampMin="0.0", ClampMax="1.0"))
	float ZoomProgress = 0.f;

	// 카메라가 쓰러진 캐릭터 쪽으로 고개를 돌리는 정도.
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="캐릭터 바라보기", ClampMin="0.0", ClampMax="1.0"))
	float FocusProgress = 0.f;

	// 시야 비네트 안쪽 반경이 목표로 좁혀지는 정도.
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="시야 안쪽 좁힘", ClampMin="0.0", ClampMax="1.0"))
	float InnerRadiusProgress = 0.f;

	// 시야 비네트 바깥 반경이 목표로 좁혀지는 정도.
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="시야 바깥 좁힘", ClampMin="0.0", ClampMax="1.0"))
	float OuterRadiusProgress = 0.f;

	// 화면이 흑백이 되는 정도.
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="흑백", ClampMin="0.0", ClampMax="1.0"))
	float GrayscaleProgress = 0.f;

	// 세상 시간이 멈추는 정도(1이면 완전히 멈춤). 사망 애니메이션도 이 시간을 따라 느려진다.
	UPROPERTY(EditAnywhere, Interp, Category="사망 연출", meta=(DisplayName="세상 멈춤", ClampMin="0.0", ClampMax="1.0"))
	float TimeStopProgress = 0.f;
};
