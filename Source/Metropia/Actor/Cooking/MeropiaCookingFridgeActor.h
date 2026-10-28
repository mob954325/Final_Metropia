/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaCookingFridgeActor.generated.h"

class UQuestInteractionComponent;

/**
 * @brief 요리 레벨의 냉장고. F키로 상호작용하면 플레이어 인벤토리 UI를 연다.
 * @author 이성호
 * @details 
 *			[20260804] 
 *			최초에 기획했을 때는 전투에서 수집하는 것을 해당 멕터에 채워서 사용하는 것이였다.
 *			현재는 그런 내용은 보류 상태인데 사용안할 가능성이 높다.
 *			추후에 창고로 사용할 여지가 있으므로 해당 클래스를 냅둔다.
 */
UCLASS()
class METROPIA_API AMeropiaCookingFridgeActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMeropiaCookingFridgeActor();

protected:
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
};
