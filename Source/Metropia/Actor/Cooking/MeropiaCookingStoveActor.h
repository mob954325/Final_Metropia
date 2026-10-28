/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "Metropia/Interface/MeropiaCookingProgressProviderInterface.h"
#include "MeropiaCookingStoveActor.generated.h"

class UQuestInteractionComponent;

class UArrowComponent;
class UMeropiaCookingProgressWidgetComponent;
class UNiagaraComponent;
class UWidgetComponent;
class AMeropiaCookingItemActor;

UENUM(BlueprintType)
enum class EMeropiaCookingStoveState : uint8
{
	Empty,
	Cooking,
	Done,
	Failed
};

/**
 * @brief 스토브 상태 전이에 따라 수행할 이펙트 동작
 */
UENUM()
enum class EMeropiaStoveEffectAction : uint8
{
	None,
	StartSteam,
	StopSteam,
	StopSteamAndFinish
};

/**
 * @brief 요리 레벨의 화구. 손질된 재료를 넣으면 일정 시간 뒤 요리가 완성된다.
 * @author 이성호
 * @details 1차 구현은 순수 타이머다. 미니게임은 보류하며, FinishCooking() 안에 삽입 지점만 주석으로 남긴다.
 *			[260804] 아이콘은 아이템을 배치했을 때 나온다 -> 무슨 아이템을 배치했는지 보여주기 위한 용도
 */
UCLASS()
class METROPIA_API AMeropiaCookingStoveActor
	: public AActor
	, public IMetropiaWorldInteractableInterface
	, public IMeropiaCookingItemReceiverInterface
	, public IMeropiaCookingProgressProviderInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMeropiaCookingStoveActor();

	UFUNCTION(BlueprintPure, Category="Cooking|Stove")
	EMeropiaCookingStoveState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Cooking|Stove")
	bool CanAcceptItemType(FGameplayTag ItemType) const;

	// 순수 상태 전환만 수행한다.(Cooking으로 변경) 타이머 예약은 TryAcceptCookingIngredient가 별도로 한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Stove")
	bool TryStartCooking(AActor* ItemActor);

	// 조리 완료 처리(결과 클래스 액터 교체 + 상태 전환). 실제로는 타이머 콜백으로 호출된다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Stove")
	void FinishCooking();

	// ElapsedSeconds가 음수면 타이머가 예약되지 않은 상태다(GetTimerElapsed의 -1). 0으로 취급한다.
	float ComputeCookProgressRatio(float ElapsedSeconds, float DurationSeconds) const;

	// 상태 전이 → 이펙트 동작 매핑. 전이표를 한 곳에 고정해 테스트로 잠근다.
	static EMeropiaStoveEffectAction ComputeStateEffectAction(
		EMeropiaCookingStoveState OldState, EMeropiaCookingStoveState NewState);

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintPure, Category="Cooking|Stove")
	UWidgetComponent* GetGuideIconWidget() const { return GuideIconWidget; }
	
	UFUNCTION(BlueprintCallable, Category="Cooking|Stove")
	bool RefreshGuideIcon();

protected:
	virtual void BeginPlay() override;
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;

	bool IsIngredientReady(const AActor* ItemActor) const;

	virtual float GetCookingProgressRatio_Implementation() const override;
	virtual bool IsCookingProgressActive_Implementation() const override;

	UPROPERTY(VisibleAnywhere, Category="Cooking|Stove")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category="Cooking|Stove")
	TObjectPtr<UMeropiaCookingProgressWidgetComponent> ProgressWidget;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove")
	float CookDurationSeconds = 5.f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove", meta=(Categories="GameItems"))
	FGameplayTag ChoppedIngredientTag;

	// GuideIconWidget에 표시할 아이콘의 출처. ChoppedIngredientTag와 매칭되는 손질된
	// 재료 중 대표 클래스 하나를 지정한다(수락 판정 자체는 여전히 ChoppedIngredientTag로 한다).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Stove")
	TSubclassOf<AMeropiaCookingItemActor> GuideItemActorClass;
	
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove")
	TObjectPtr<USceneComponent> ItemOffsetSceneComponent; // test
	
	UPROPERTY(VisibleAnywhere, Category="Cooking|Stove")
	TObjectPtr<UWidgetComponent> GuideIconWidget;

	// 조리 중 지속되는 김. 루프이므로 데이터에셋 항목의 bAutoDestroy는 false여야 한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove", meta=(Categories="Niagara"))
	FGameplayTag SteamNiagaraTag;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove", meta=(Categories="Niagara"))
	FGameplayTag FinishNiagaraTag;

	// 김과 완성 이펙트가 나올 위치. ItemPositionOffset과 분리해 둔다 —
	// 재료는 화구 바닥에 놓이지만 김은 냄비 위에서 올라와야 해서 높이가 다르다.
	// 하나로 묶으면 한쪽을 맞출 때 다른 쪽이 반드시 틀어진다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Stove")
	FVector EffectPositionOffset = FVector::ZeroVector;

private:
	bool TryAcceptCookingIngredient(AActor* ItemActor);
	bool TryReplaceWithCookedItem();

	// 상태 전환을 한 곳으로 모은다. 이펙트 전환이 여기에만 존재하도록 하기 위해서다.
	void SetState(EMeropiaCookingStoveState NewState);

	void StartSteam();
	void StopSteam();
	void SpawnFinishEffect() const;
	void UpdateGuideIconVisibility();

	UPROPERTY(Transient)
	TObjectPtr<AActor> CookingItemActor;

	EMeropiaCookingStoveState State = EMeropiaCookingStoveState::Empty;

	FTimerHandle CookTimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> SteamComponent;
};
