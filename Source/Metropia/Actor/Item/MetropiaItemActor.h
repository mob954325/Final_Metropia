/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
/**
 *	@brief		아이템의 베이스가 될 액터입니다
 *	@author		이창진
 *	@todo		지금은 ItemComponent를 직접 세팅하지만, 이후에 Data Asset으로 추가하여 변경해야 함.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaItemActor.generated.h"

class UQuestInteractionComponent;

class UInv_InventoryComponent;
class UNiagaraComponent;
class UInv_ItemComponent;

UCLASS()
class METROPIA_API AMetropiaItemActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMetropiaItemActor();

	UInv_ItemComponent* GetItemComponent() const
	{
		return ItemComponent;
	}
	
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
private:
	void PlayerGetItem(AActor* Interactor);
	UInv_InventoryComponent*  GetInventoryComponent(AActor* Interactor);
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInv_ItemComponent> ItemComponent;
};
