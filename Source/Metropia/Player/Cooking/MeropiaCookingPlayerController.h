/*
* [260922] CookingMoneyWidgetController 컴포넌트 추가
* [260922] CookingTimerWidgetController 컴포넌트 추가
* [260923] 주문 목록 프레젠터 컴포넌트 추가
* [261006] 사망 시에도 재료 옮길 수 있게 수정
* [261006] 상호작용 위젯 컨트롤러 컴포넌트 추가
* @date 2026-10-06
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "MeropiaCookingPlayerController.generated.h"

class AMetropiaCookingCustomerCharacter;
class UMetropiaInteractionWidgetController;
class UMetropiaOptionWidgetController;
class UMetropiaSystemWidgetController;
class UCookingIncomeWidgetController;
class UCookingOrderWidgetController;
class UCookingTimerWidgetController;
class UInv_InventoryComponent;
class UInv_InventoryControllerComponent;
class UInv_InventoryItem;
class UInputMappingContext;
class UInputAction;
class UMeropiaCookingIngredientSelectionWidget;
class UMetropiaAbilitySystemComponent;
class UMetropiaInputConfig;
struct FInputActionValue;

/**
 * @brief AMeropiaCookingLevelCharacter 캐릭터 컨트롤러
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMeropiaCookingPlayerController();
	
	virtual void BeginPlay() override;

	// 클라이언트의 주문 클릭은 소유한 컨트롤러를 통해 서버에 전달한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Customer")
	bool RequestServeCustomer(AMetropiaCookingCustomerCharacter* Customer);

	UFUNCTION(BlueprintPure, Category="Cooking|Inventory")
	UInv_InventoryComponent* GetPlayerInventoryComponent() const { return PlayerInventoryComponent; }

	UFUNCTION(BlueprintPure, Category="Cooking|Inventory")
	UInv_InventoryControllerComponent* GetInventoryControllerComponent() const { return InventoryControllerComponent; }

	UCookingOrderWidgetController* GetCookingOrderWidgetController() const { return CookingOrderController; }

	UFUNCTION(BlueprintCallable, Category="Cooking|IngredientSelection")
	void OpenCookingIngredientSelection(
		AActor* CookingStation,
		FGameplayTag AcceptedIngredientTag,
		const FText& Title);

	UFUNCTION(BlueprintPure, Category="Cooking|IngredientSelection")
	bool IsCookingIngredientSelectionOpen() const;

	UFUNCTION(BlueprintCallable, Category="Cooking|IngredientSelection")
	void CloseCookingIngredientSelection();

protected:
	virtual void SetupInputComponent() override;

	void Move(const FInputActionValue& InputActionValue);
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> CookingInputContext;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UMetropiaInputConfig> CookingInputConfig;

	// 조리 재료에는 Server_ConsumeItem이 OnConsume을 실행하는 FInv_ConsumableFragment를 추가하지 않는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInv_InventoryComponent> PlayerInventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInv_InventoryControllerComponent> InventoryControllerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Money", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCookingIncomeWidgetController> CookingMoneyController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Timer", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCookingTimerWidgetController> CookingTimerController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Order", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCookingOrderWidgetController> CookingOrderController;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Metropia|Widget", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMetropiaSystemWidgetController> SystemWidgetController;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Metropia|Widget", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMetropiaOptionWidgetController> OptionWidgetController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Metropia|Widget", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMetropiaInteractionWidgetController> InteractionWidgetControllerComponent;


	UPROPERTY(EditDefaultsOnly, Category="Cooking|IngredientSelection")
	TSubclassOf<UMeropiaCookingIngredientSelectionWidget> IngredientSelectionWidgetClass;

private:
	// 복귀 후 아이템 처리 경로만 관련 자동화 테스트에 공개한다.
	friend class FMetropiaBattleStockSuccessTest;
	friend class FMetropiaBattleStockFailureTest;

	UFUNCTION(Server, Reliable)
	void ServerServeCustomer(AMetropiaCookingCustomerCharacter* Customer);

	// 조종 중인 폰의 ASC. 요리 컨트롤러에는 전투 쪽 UMetropiaAbilityInputComponent가 없어서
	// Move / InputTag* 가 공통으로 쓸 조회 지점을 하나로 모아둔다.
	UMetropiaAbilitySystemComponent* GetPawnAbilitySystemComponent() const;

	UFUNCTION()
	void HandleCookingIngredientSelected(UInv_InventoryItem* SelectedItem);
	void ImportIngredientStockFromInventory();

	bool TryDeliverItemToCookingStation(
		AActor* CookingStation,
		AActor* ItemActor) const;

	UPROPERTY(Transient)
	TObjectPtr<UMeropiaCookingIngredientSelectionWidget> IngredientSelectionWidget;

	UPROPERTY(Transient)
	TObjectPtr<AActor> ActiveCookingStation;

	FGameplayTag ActiveAcceptedIngredientTag;
};
