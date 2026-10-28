/*
* [261023] 퀘스트 상호작용 ID 컴포넌트의 Tick 비활성화
*/
// @date 2026-10-23
#include "QuestInteractionComponent.h"

UQuestInteractionComponent::UQuestInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}
