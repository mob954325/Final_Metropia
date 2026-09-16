/*
* [260714] 탄착 피격 이펙트 GameplayCueNotify_Static 신규 작성
* [260720] 하나의 큐가 월드재생이펙트(탄착 위치)와 크로스헤어이펙트(화면중앙)를 함께 표시하도록 확장.
*          위젯 필드를 World/Crosshair로 분리하고 각 재생 애니 이름을 데이터로 지정.
* @date 2026-07-20
*/

/**
 * @class : GameplayCue.HitEffect.* 실행 시 월드 탄착 위치와 사수 크로스헤어 중앙에 히트 이펙트를 표시하는 정적 큐 노티파이
 * @author : 강성근
 * @details :
 * 		- BP 파생 애셋 2종(일반/치명타)이 각각 GameplayCueTag와 표시할 위젯/애니 이름을 지정한다.
 * 		- 월드재생이펙트: 탄착 위치에 히트 이펙트 액터를 스폰(모든 클라이언트).
 * 		- 크로스헤어이펙트: 사수 본인 화면의 WBP_Crosshair 메인 캔버스 중앙에 위젯 표시(로컬 조종 여부로 게이트).
 * 		- 정적(CDO) 큐이므로 상태를 갖지 않으며, Executed 이벤트에서 표시만 수행한다.
 * 		- 큐 실행은 서버 ASC의 ExecuteGameplayCue 멀티캐스트로 각 클라이언트 로컬에서 수행된다.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GameplayTagContainer.h"
#include "MetropiaHitEffectCueNotify.generated.h"

class AMetropiaHitEffectActor;
class UUserWidget;

UCLASS()
class METROPIA_API UMetropiaHitEffectCueNotify : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UMetropiaHitEffectCueNotify();

	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

	// [월드재생이펙트] 탄착 위치에 스폰할 히트 이펙트 액터 클래스
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|World")
	TSubclassOf<AMetropiaHitEffectActor> HitEffectActorClass;

	// [월드재생이펙트] 탄착 위치 액터에 표시할 위젯 클래스 (일반/치명타 WBP를 BP 애셋별로 지정)
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|World")
	TSubclassOf<UUserWidget> WorldHitEffectWidgetClass;

	// [월드재생이펙트] 재생할 위젯 애니메이션 이름 (None이면 위젯의 Animation_Hit 폴백)
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|World")
	FName WorldHitAnimationName = NAME_None;

	// [크로스헤어이펙트] 사수 화면중앙에 표시할 위젯 클래스 (없으면 크로스헤어 표시 생략)
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|Crosshair")
	TSubclassOf<UUserWidget> CrosshairHitEffectWidgetClass;

	// [크로스헤어이펙트] 재생할 위젯 애니메이션 이름 (None이면 위젯의 Animation_Hit 폴백)
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|Crosshair")
	FName CrosshairHitAnimationName = NAME_None;

	// [혈흔이펙트] 피격 대상이 CanBleed()면 이 태그로 파티클을 스폰한다. 비어 있으면 혈흔을 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect|Blood")
	FGameplayTag BloodNiagaraTag;
};
