/*
* [261023] 퀘스트 상호작용 대상을 식별하는 ID 컴포넌트 추가
* [261023] ID 편집 카테고리를 Quest Interaction으로 단순화
*/
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuestInteractionComponent.generated.h"

/**
 * @brief 퀘스트에서 구분할 상호작용 대상의 ID를 보관한다.
 */
UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UQuestInteractionComponent : public UActorComponent
{

	GENERATED_BODY()

public:
	UQuestInteractionComponent();

	UFUNCTION(BlueprintPure, Category="Metropia|Quest|Interaction")
	FName GetInteractionId() const { return InteractionId; }

private:
	// 특정 배치 액터를 구분하려면 인스턴스마다 고유한 값을 지정한다. None은 미지정이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest Interaction", meta=(AllowPrivateAccess="true"))
	FName InteractionId = NAME_None;
};
