/*
* [261002] 기존 구현 액터도 컨트롤러 기본 설정으로 표시할 수 있도록 초기화 기본 구현 추가
* [261002] 소유 액터에서 상호작용 데이터 컴포넌트를 조회하는 기본 구현 추가
* @date 2026-10-02
*/

#include "MetropiaWorldInteractableInterface.h"

#include "GameFramework/Actor.h"
#include "Metropia/Components/Interaction/MetropiaInteractionDataComponent.h"

UMetropiaInteractionDataComponent* IMetropiaWorldInteractableInterface::GetInteractionDataComponent_Implementation() const
{
	const AActor* Owner = Cast<AActor>(_getUObject());
	return IsValid(Owner) ? Owner->FindComponentByClass<UMetropiaInteractionDataComponent>() : nullptr;
}

void IMetropiaWorldInteractableInterface::InitializeInteraction_Implementation(
	UMetropiaInteractionWidgetController* InteractionController)
{
	// 대상별 데이터는 C++ 또는 Blueprint에서 이 이벤트를 재정의하여 설정한다.
}
