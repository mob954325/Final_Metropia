/*
* [260730] 아이콘 생성/표시 로직을 UMetropiaInteractionIconComponent로 분리하고,
*          이 클래스는 적 사망 판정만 담당하는 파생 클래스로 축소.
* @date 2026-07-30
*/

#include "MetropiaEnemyInteractionIconComponent.h"

#include "Metropia/Interface/MetropiaCombatInterface.h"

void UMetropiaEnemyInteractionIconComponent::RefreshInteractionAvailableFromOwner()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !Owner->Implements<UMetropiaCombatInterface>())
	{
		return;
	}

	// 시체가 되어야 루팅 상호작용이 가능하다.
	SetInteractionAvailable(IMetropiaCombatInterface::Execute_IsDead(Owner));
}
