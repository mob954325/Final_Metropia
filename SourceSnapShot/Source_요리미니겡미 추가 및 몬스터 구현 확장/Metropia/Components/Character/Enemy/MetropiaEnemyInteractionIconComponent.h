/*
* [260730] 아이콘 생성/표시 로직을 UMetropiaInteractionIconComponent로 분리하고,
*          이 클래스는 적 사망 판정만 담당하는 파생 클래스로 축소.
* @date 2026-07-30
*/

#pragma once

#include "CoreMinimal.h"
#include "Metropia/Components/UI/Interaction/MetropiaInteractionIconComponent.h"
#include "MetropiaEnemyInteractionIconComponent.generated.h"

/**
 * @brief 적 전용 상호작용 아이콘 컴포넌트. 사망 시점을 상호작용 가능 시점으로 해석한다.
 * @authors 강성근
 * @details
 *		- 아이콘 생성과 표시/활성 판정은 모두 UMetropiaInteractionIconComponent가 한다.
 *		  이 클래스는 "언제 상호작용 가능해지는가"만 정의한다.
 *		- 사망 푸시(AMetropiaEnemyCharacterBase의 SetInteractionAvailable)만으로는 부족하다.
 *		  Die_Implementation은 PostGameplayEffectExecute 경유라 서버에서만 실행되므로 클라이언트는 푸시를 받지 못한다.
 *		  그래서 BeginPlay와 ViewSphere 진입 시점에 리플리케이션된 사망 상태를 직접 읽는다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaEnemyInteractionIconComponent : public UMetropiaInteractionIconComponent
{
	GENERATED_BODY()

protected:
	/**
	 * @brief 소유 액터의 현재 사망 여부를 읽어 상호작용 가능 상태를 맞춘다.
	 * @details IsDead()는 UMetropiaLifeStateComponent의 리플리케이션된 bDead를 읽으므로 모든 머신에서 옳은 값을 준다.
	 */
	virtual void RefreshInteractionAvailableFromOwner() override;
};
