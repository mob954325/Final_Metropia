/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
/*
* [261020] 상호작용 가능할 때(포커스) 스포너 위에 키·문장 안내 위젯 표시
* [261020] 상호작용을 받을 때 안내 위젯의 점멸 애니메이션을 한 번 재생(MulticastPlayPromptFlash)
* @date 2026-10-20
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaItemSpawner.generated.h"

class UQuestInteractionComponent;

class AMeropiaCookingItemActor;
class ATargetPoint;
class UStaticMeshComponent;
class UWidgetComponent;

/**
 * @brief 요리 레벨의 아이템 스포너. F키로 상호작용하면 지정된 아이템 한 개를
 *        SpawnPoint 위치 바닥에 떨어뜨린다. 아이템을 손에 직접 들려주지는 않는다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaItemSpawner : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMetropiaItemSpawner();

	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;
	
	UFUNCTION(BlueprintPure, Category="Cooking|Spawner")
	UStaticMeshComponent* GetSpawnerMesh() const { return SpawnerMesh; }

	UFUNCTION(BlueprintPure, Category="Cooking|Spawner")
	UWidgetComponent* GetItemIconWidget() const { return ItemIconWidget; }

	/**
	 * @brief ItemActorClass의 인벤토리 아이콘을 아이콘 위젯에 반영한다.
	 * @details 아이콘을 실제로 설정했으면 true를 반환한다.
	 *          BeginPlay가 호출하며, 런타임에 ItemActorClass를 바꿨을 때 BP에서도 호출할 수 있다.
	 */
	UFUNCTION(BlueprintCallable, Category="Cooking|Spawner")
	bool RefreshItemIcon();

	// 스폰할 아이템 종류. 스포너 하나당 한 종류만 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TSubclassOf<AMeropiaCookingItemActor> ItemActorClass;

	// 아이템이 떨어질 위치. 월드에서 지정한다. 지정하지 않으면 스포너 자신의 트랜스폼을 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<ATargetPoint> SpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<UMaterialInterface> FocusOverlayMaterial;

	// 상호작용 가능할 때(로컬 플레이어가 이 스포너를 포커스했을 때) 스포너 위에 보이는 안내 위젯.
	// WidgetClass는 BP에서 UMetropiaInteractionActionWidget 기반 WBP(BP_InteractionActionWidget)로 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Spawner|Prompt")
	TObjectPtr<UWidgetComponent> PromptWidget;

	// 안내 위젯에 표시할 키의 입력 액션 행(IADT_Interaction의 Take)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner|Prompt",
		meta=(RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle PromptInputAction;

	// 안내 위젯에 표시할 문장
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner|Prompt")
	FText PromptText;

protected:
	virtual void BeginPlay() override;

	// 스폰할 아이템이 무엇인지 보여주는 월드 아이콘. WidgetClass는 BP에서 UWorldIconWidget 기반 WBP로 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Spawner")
	TObjectPtr<UWidgetComponent> ItemIconWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Spawner")
	TObjectPtr<UStaticMeshComponent> SpawnerMesh;

	// 상호작용을 받았을 때 안내 위젯의 점멸 애니메이션을 한 번 재생한다.
	// 상호작용은 서버에서 처리되므로 각 머신의 위젯이 재생하도록 멀티캐스트한다. 보이지 않는 위젯은 재생하지 않는다.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayPromptFlash();

private:
	// 안내 위젯에 키와 문장을 전달한다. WidgetClass가 없는 BP에서는 아무것도 하지 않는다.
	void ApplyPromptContent();
};
