

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaItemSpawner.generated.h"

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
protected:
	virtual void BeginPlay() override;

	// 스폰할 아이템이 무엇인지 보여주는 월드 아이콘. WidgetClass는 BP에서 UWorldIconWidget 기반 WBP로 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Spawner")
	TObjectPtr<UWidgetComponent> ItemIconWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Spawner")
	TObjectPtr<UStaticMeshComponent> SpawnerMesh;
};
