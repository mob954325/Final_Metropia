/*
* [260714] 탄착 피격 이펙트 GameplayCueNotify_Static 신규 작성
* @date 2026-07-14
*/

/**
 * @class : GameplayCue.HitEffect.* 실행 시 탄착 위치에 히트 이펙트 액터를 스폰하는 정적 큐 노티파이
 * @author : 강성근
 * @details :
 * 		- BP 파생 애셋 2종(일반/치명타)이 각각 GameplayCueTag와 HitEffectWidgetClass를 지정한다.
 * 		- 정적(CDO) 큐이므로 상태를 갖지 않으며, Executed 이벤트에서 액터 스폰만 수행한다.
 * 		- 큐 실행은 서버 ASC의 ExecuteGameplayCue 멀티캐스트로 각 클라이언트 로컬에서 수행된다.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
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

	// 탄착 위치에 스폰할 히트 이펙트 액터 클래스
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect")
	TSubclassOf<AMetropiaHitEffectActor> HitEffectActorClass;

	// 액터의 위젯컴포넌트에 표시할 위젯 클래스 (일반/치명타 WBP를 BP 애셋별로 지정)
	UPROPERTY(EditDefaultsOnly, Category="Metropia|HitEffect")
	TSubclassOf<UUserWidget> HitEffectWidgetClass;
};
