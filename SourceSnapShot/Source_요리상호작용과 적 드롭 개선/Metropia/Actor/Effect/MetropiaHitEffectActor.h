/*
* [260714] 탄착 지점 피격 이펙트 위젯을 표시하는 월드 액터 신규 작성
* [260715] 위젯 소유 액터 명시 주입으로 애니 종료 파괴 경로 수정 (Outer 체인 무효 — InitWidget은 GameInstance outer)
* [260720] InitHitEffect가 재생 애니 이름을 함께 받아 위젯에 주입
* @date 2026-07-20
*/

/**
 * @class : 탄착 지점에 스폰되어 위젯컴포넌트로 피격 이펙트를 표시하는 액터
 * @author : 강성근
 * @details :
 * 		- GameplayCueNotify(UMetropiaHitEffectCueNotify)가 탄착 위치에 스폰하고 위젯 클래스를 주입한다.
 * 		- InitHitEffect에서 위젯 초기화 직후 위젯에 자신(this)을 소유 액터로 명시 주입한다.
 * 		  위젯 애니메이션 종료 시 위젯이 주입받은 액터를 Destroy하며, 애니메이션이 없을 때를 대비해 LifeSpan 폴백을 둔다.
 * 		- 큐가 각 클라이언트 로컬에서 실행되므로 이 액터는 복제하지 않는다.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaHitEffectActor.generated.h"

class UUserWidget;
class UWidgetComponent;

UCLASS()
class METROPIA_API AMetropiaHitEffectActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaHitEffectActor();

	// 표시할 피격 이펙트 위젯 클래스와 재생 애니 이름을 지정하고 위젯을 초기화한다. 스폰 직후 1회 호출.
	void InitHitEffect(TSubclassOf<UUserWidget> InWidgetClass, FName InAnimationName);

	// 위젯 애니메이션이 없거나 재생에 실패했을 때를 대비한 수명 폴백(초)
	UPROPERTY(EditAnywhere, Category="Metropia|HitEffect", meta=(ClampMin="0"))
	float FallbackLifeSpan = 2.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Metropia|HitEffect")
	TObjectPtr<UWidgetComponent> HitEffectWidgetComponent;
};
