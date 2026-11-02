/*
* [261029] 영업 종료 시 도마 아이템과 썰기 진행도 및 완료 지연 초기화
* @date 2026-10-29
*/
/*
* [261028] 도마 포커스 하이라이트를 후처리 외곽선으로 교체하고 기존 스텐실 복원
* @date 2026-10-28
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
* [261023] 도마 위에 놓이는 아이템 크기(PlacedItemScale) 설정 추가
*/
// @date 2026-10-23
/*
* [261013] 도마 연타 가이드 표시 및 상호작용 점등 연결 추가
* @date 2026-10-13
* [261016] 재료를 놓은 순간부터 썰기가 끝날 때까지 플레이어 이동 잠금(bLockPlayerMovementWhileChopping) 추가
* @date 2026-10-16
* [261019] 마지막 타격 후 김밥 획득을 지연시키는 ChopCompleteDelay(Finishing 상태) 추가
* @date 2026-10-19
* [261020] 연타 안내를 BP_InteractionActionWidget으로 교체(키 행 CuttingBoardGuideInputAction, 문장 CuttingBoardGuideText, 입력마다 PlayFlash)
* [261020] 상호작용 가능 시(포커스, State가 Empty일 때만) 보이는 안내 위젯 PromptWidget 추가
* [261020] 영업 라운드 중에만 상호작용 가능하도록 제한(IsInteractionAllowed), 영업 종료 시 이동 잠금 해제
* @date 2026-10-20
*/
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/Interface/MeropiaCookingProgressProviderInterface.h"
#include "MeropiaCookingCuttingBoardActor.generated.h"

class UQuestInteractionComponent;

class UMeropiaCookingHeldItemComponent;
class USphereComponent;
class UCameraShakeBase;
class UMaterialInterface;
class UMeropiaCookingProgressWidgetComponent;
class UWidgetComponent;
class AMeropiaCookingItemActor;
class AMeropiaCookingLevelCharacter;
class AMetropiaCookingCustomerSpawner;

UENUM(BlueprintType)
enum class EMeropiaCookingCuttingBoardState : uint8
{
	Empty,
	IngredientPlaced,
	Chopped,
	Failed,
	Finishing // 마지막 타격 뒤 ChopCompleteDelay 동안 김밥을 넘기기 전 대기. BP에 저장된 값이 밀리지 않도록 항상 마지막에 둔다.
};

/**
 * @brief 요리 레벨의 도마. 원재료를 놓고 F키를 연타해서 손질한다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingCuttingBoardActor : public AActor, public IMetropiaWorldInteractableInterface, public IMeropiaCookingItemReceiverInterface, public IMeropiaCookingProgressProviderInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMeropiaCookingCuttingBoardActor();

	UFUNCTION(BlueprintPure, Category="Cooking|CuttingBoard")
	EMeropiaCookingCuttingBoardState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Cooking|CuttingBoard")
	bool CanAcceptItemType(FGameplayTag ItemType) const;

	// 진행도 계산
	float ComputeChopProgressRatio(int32 Progress, int32 Required) const;

	UFUNCTION(BlueprintPure, Category="Cooking|CuttingBoard")
	UWidgetComponent* GetGuideIconWidget() const { return GuideIconWidget; }

	/**
	 * @brief GuideItemActorClass의 인벤토리 아이콘을 GuideIconWidget에 반영한다.
	 * @details 아이콘을 실제로 설정했으면 true를 반환한다. BeginPlay가 호출하며,
	 *          런타임에 GuideItemActorClass를 바꿨을 때 BP에서도 호출할 수 있다.
	 */
	UFUNCTION(BlueprintCallable, Category="Cooking|CuttingBoard")
	bool RefreshGuideIcon();

	UFUNCTION(BlueprintPure, Category="Cooking|CuttingBoard")
	bool CanCook(AActor* Interactor) const;
	
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|CuttingBoard")
	void PlaySlice(int SliceProcessCount);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;

	virtual float GetCookingProgressRatio_Implementation() const override;
	virtual bool IsCookingProgressActive_Implementation() const override;
	
	// 식별 후 생성할 아이템
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> VegitableKimbap; // 채소 + 김밥
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> MeatKimbap; // 고기 + 김밥
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> VegitableMeatKimbap; // 채소 + 고기 + 김밥
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> NormalKimbap; // 김밥만 있을 때 (충무김밥)
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> EctoplasmKimbap; // 엑토플라즘 + 김밥 (치즈김밥)
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	TSubclassOf<AMeropiaCookingItemActor> MeatEctoplasmKimbap; // 고기 + 엑토플라즘 + 김밥 (고단백 김밥)

	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard")
	int32 ChopPressesRequired = 5;

	// 마지막 타격 후 김밥을 플레이어에게 넘기기까지의 지연(초). 0이면 즉시 넘긴다.
	// 지연 동안 김밥은 도마 위에 남고, 이동 잠금(bLockPlayerMovementWhileChopping)도 유지된다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CuttingBoard", meta=(ClampMin="0.0", Units="s"))
	float ChopCompleteDelay = 0.f;

	// 아이템 식별용 태그 
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	FGameplayTag RawIngredientTag;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	FGameplayTag KimbapIngredientTag;
	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	FGameplayTag VegetableIngredientTag;
	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	FGameplayTag MeatIngredientTag;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard", meta=(Categories="GameItems"))
	FGameplayTag EctoplasmIngredientTag;
	
	// GuideIconWidget에 표시할 아이콘의 출처. RawIngredientTag와 매칭되는 원재료 중
	// 대표 클래스 하나를 지정한다(수락 판정 자체는 여전히 RawIngredientTag로 한다).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CuttingBoard")
	TSubclassOf<AMeropiaCookingItemActor> GuideItemActorClass;

	// 연타 안내 위젯(BP_InteractionActionWidget)에 표시할 키의 입력 액션 행과 문장
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|CuttingBoard",
		meta=(RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle CuttingBoardGuideInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|CuttingBoard")
	FText CuttingBoardGuideText;

	// 상호작용 가능할 때(로컬 플레이어가 도마를 포커스했고 State가 Empty일 때) 보이는 안내 위젯.
	// WidgetClass는 BP에서 UMetropiaInteractionActionWidget 기반 WBP(BP_InteractionActionWidget)로 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|CuttingBoard|Prompt")
	TObjectPtr<UWidgetComponent> PromptWidget;

	// 안내 위젯에 표시할 키의 입력 액션 행과 문장
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|CuttingBoard|Prompt",
		meta=(RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle PromptInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|CuttingBoard|Prompt")
	FText PromptText;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard")
	TSubclassOf<UCameraShakeBase> ChopCameraShakeClass;
	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard")
	float ChopShakeScale = 1.0f;

	UPROPERTY(VisibleAnywhere, Category="Cooking|CuttingBoard")
	TObjectPtr<USphereComponent> DetectionVolume;
	
	UPROPERTY(editDefaultsOnly, Category="Cooking|CuttingBoard")
	TObjectPtr<UStaticMeshComponent> TableMesh;
	
	UPROPERTY(editDefaultsOnly, Category="Cooking|CuttingBoard")
	TObjectPtr<UStaticMeshComponent> CuttingBoardMesh;
	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|CuttingBoard")
	FVector ItemPositionOffset; // CuttingBoardMesh에 올라올 아이템 오프셋 값

	// 도마 위에 놓인 아이템의 크기. 서버에서만 적용되며, 스폰되는 김밥과 교체 완성품은 스폰 transform으로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CuttingBoard")
	FVector PlacedItemScale = FVector(0.5f, 0.5f, 0.5f);

	UPROPERTY(VisibleAnywhere, Category="Cooking|CuttingBoard")
	TObjectPtr<UMeropiaCookingProgressWidgetComponent> ProgressWidget;

	// 어떤 재료를 놓아야 하는지 보여주는 월드 아이콘. WidgetClass는 BP에서
	// UWorldIconWidget 기반 WBP로 지정한다. Empty가 아닐 때(재료가 놓여 있을 때)만 보인다.
	UPROPERTY(VisibleAnywhere, Category="Cooking|CuttingBoard")
	TObjectPtr<UWidgetComponent> GuideIconWidget;

	UPROPERTY(VisibleAnywhere, Category="Cooking|CuttingBoard")
	TObjectPtr<USceneComponent> SceneRoot;

	// 플레이어가 이 도마를 포커스했고 그 플레이어가 조합 가능(CanCook)할 때만 TableMesh/CuttingBoardMesh에 덮어씌우는 머티리얼.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CuttingBoard")
	TObjectPtr<UMaterialInterface> FocusOverlayMaterial;

	// true면 플레이어가 F로 재료를 놓은 순간부터 썰기가 끝날 때(완성품 수령, 손이 가득 차 대기)까지 플레이어 이동을 막는다.
	// 던져서 도마에 닿은 재료는 도마 앞에 있다고 볼 수 없으므로 잠그지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|CuttingBoard")
	bool bLockPlayerMovementWhileChopping = true;

private:
	// 썰기 동안 이동을 막을 플레이어 잠금/해제. 해제는 SetState(IngredientPlaced를 벗어날 때)와 EndPlay에서 한다.
	void LockChopperMovement(AActor* Interactor);
	void ReleaseChopperMovement();

	TWeakObjectPtr<AMeropiaCookingLevelCharacter> LockedChopper;

	// 영업 시작/종료 시점에 호출된다. 안내 위젯과 오버레이를 현재 상태에 맞게 갱신한다.
	UFUNCTION()
	void HandleCustomerSpawnStart(float Duration);

	// 영업이 끝나면 F 입력이 막히므로, 썰기 중이던 플레이어의 이동 잠금을 풀어 둔다. 도마 위 재료와 진행도는 그대로 둔다.
	// [261029] 재료/진행도 보존을 종료 정리로 변경: 아이템 제거, Empty 전환, 완료 지연 취소 및 진행도 위젯 갱신.
	UFUNCTION()
	void HandleCustomerSpawnEnd();

	// 영업 라운드 중이어야 도마를 쓸 수 있다. 레벨에 손님 스포너가 없으면 제한하지 않는다.
	bool IsInteractionAllowed();
	void BindCustomerSpawner();

	TWeakObjectPtr<AMetropiaCookingCustomerSpawner> CachedCustomerSpawner;

	// 포커스 중인 플레이어의 CanCook 결과에 맞춰 오버레이를 켜고 끈다.
	// 플레이어가 든 아이템이 바뀌거나 도마 상태가 바뀔 때마다 호출된다.
	UFUNCTION()
	void RefreshFocusHighlight();
	void UnbindFocusedHeldComponent();
	// [261028] FocusOverlayMaterial에는 스포너와 같은 후처리 MI를 지정한다.
	void ClearFocusOutline();
	struct FFocusDepthState
	{
		bool bRenderCustomDepth = false;
		int32 StencilValue = 0;
		uint8 StencilWriteMask = 0;
	};
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FFocusDepthState> FocusDepthStates;

	// 현재 이 도마를 포커스 중인 플레이어의 HeldComponent.
	TWeakObjectPtr<UMeropiaCookingHeldItemComponent> FocusedHeldComponent;
	bool bIsFocused = false;

	void PutActorOnItemPositionOffset(AMeropiaCookingItemActor* ItemACtor);
	// PlacedItemScale로 스폰한다. 스폰 스케일이 아이템 원본 스케일로 저장되므로 OriginalScale로 되돌려 둔다.
	AMeropiaCookingItemActor* SpawnPlacedItem(TSubclassOf<AMeropiaCookingItemActor> ItemClass,
		const FTransform& BaseTransform, const FVector& OriginalScale) const;
	bool TryAcceptRawIngredient(AActor* ItemActor);
	void AdvanceChopProgress(AActor* Interactor);
	void CompleteChop(AActor* Interactor); // 마지막 타격 뒤 완성품 전달. 지연이 없으면 즉시, 있으면 타이머가 호출한다.
	void OnChopCompleteDelayElapsed();
	bool TryReplaceWithChoppedItem();
	bool TryHandOverPlacedItem(AActor* Interactor); // 도마 위 완성품을 플레이어 손으로 넘긴다
	void ShakeCamera(AActor* Interactor);
	
	AMeropiaCookingItemActor* CheckIngredient(UMeropiaCookingHeldItemComponent* heldComp); // 조합 확인
	TSubclassOf<AMeropiaCookingItemActor> ResolveCookingItemClass(const UMeropiaCookingHeldItemComponent* HeldComponent) const;

	// 상태 전환을 한 곳으로 모은다. 가이드 아이콘 표시/숨김이 여기에만 존재하도록 하기 위해서다.
	void SetState(EMeropiaCookingCuttingBoardState NewState);
	void UpdateGuideIconVisibility();
	void UpdateCuttingBoardGuideVisibility();
	// 연타 안내가 떠 있는 동안 칼질하는 플레이어의 머리 위 재료 소지 패널을 숨긴다(KAN-1093).
	void UpdateChopperHeldPanel();
	void FlashCuttingBoardGuide();

	// 안내 위젯에 키와 문장을 전달한다. WidgetClass가 지정되지 않았으면 아무것도 하지 않는다.
	void ApplyPromptContent();
	// 포커스 중이고 State가 Empty일 때만 안내 위젯을 보인다.
	void UpdatePromptVisibility();

	// BP의 가이드 컴포넌트는 위젯 클래스 기준으로 찾아 연결한다.
	TWeakObjectPtr<UWidgetComponent> CuttingBoardGuideComponent;

	UPROPERTY(Transient, BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	TObjectPtr<AActor> PlacedItemActor;

	EMeropiaCookingCuttingBoardState State = EMeropiaCookingCuttingBoardState::Empty;

	int32 ChopProgress = 0;

	FTimerHandle ChopCompleteTimerHandle;
	// 지연 뒤 김밥을 받을 플레이어. 타이머 콜백은 인자를 받을 수 없어 따로 들고 있는다.
	TWeakObjectPtr<AActor> PendingHandOverInteractor;
};
