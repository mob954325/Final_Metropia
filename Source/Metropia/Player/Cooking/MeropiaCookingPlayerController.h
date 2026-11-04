/*
* [260922] CookingMoneyWidgetController 컴포넌트 추가
* [260922] CookingTimerWidgetController 컴포넌트 추가
* [260923] 주문 목록 프레젠터 컴포넌트 추가
* [261006] 사망 시에도 재료 옮길 수 있게 수정
* [261006] 상호작용 위젯 컨트롤러 컴포넌트 추가
* @date 2026-10-06
* [261013] 장사 라운드 중 A/D로 정차 지점(TargetPoint) 사이를 자동 이동하는 레인 이동 추가
* @date 2026-10-13
* [261104] 재료 지정을 FName ItemId 하드코딩에서 아이템 액터 BP 참조(ItemType 태그 정확 비교)로 변경
* @date 2026-11-04
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "MeropiaCookingPlayerController.generated.h"

class AMetropiaCookingCustomerCharacter;
class AMetropiaItemActor;
class ATargetPoint;
class UCharacterMovementComponent;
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

	/**
	 * @brief 장사 라운드 동안 A/D가 정차 지점 사이의 자동 이동이 되도록 전환한다.
	 * @details Stops는 넘겨받은 순서와 무관하게 이동 기준(카메라 시점) 좌→우로 정렬해 사용한다.
	 */
	void BeginLaneMove(const TArray<ATargetPoint*>& Stops);

	// 레인 이동을 끝내고 WASD 이동으로 되돌린다.
	void EndLaneMove();

	UFUNCTION(BlueprintPure, Category="Cooking|Movement")
	bool IsLaneMoveActive() const { return bLaneMoveActive; }

	// 주어진 회전(이동 기준)의 오른쪽 축 기준으로 왼쪽에서 오른쪽 순서가 되도록 정렬한다.
	static void SortLaneStopsLeftToRight(TArray<ATargetPoint*>& Stops, const FRotator& BasisRotation);

	/**
	 * @brief A/D 한 번에 이동할 정차 지점 인덱스를 구한다.
	 * @param StopOffsets 정차 지점들의 오른쪽 축 좌표(좌→우 정렬 상태)
	 * @param BaseIndex 현재 서 있거나 향하고 있는 정차 지점. 없으면 INDEX_NONE
	 * @param PawnOffset 폰의 오른쪽 축 좌표. BaseIndex가 없을 때만 쓴다.
	 * @param Direction 오른쪽(D)이면 +1, 왼쪽(A)이면 -1
	 * @return 이동할 인덱스. 갈 곳이 없으면(양 끝 등) INDEX_NONE
	 */
	static int32 ResolveLaneTarget(const TArray<float>& StopOffsets, int32 BaseIndex, float PawnOffset, int32 Direction, float Tolerance);

protected:
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	void Move(const FInputActionValue& InputActionValue);
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> CookingInputContext;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction;

	// true면 A/D(좌우) 이동 입력을 반전한다. W/S는 영향이 없다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input")
	bool bInvertHorizontalMove = false;

	// true면 W/S(앞뒤) 이동 입력을 반전한다. A/D는 영향이 없다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input")
	bool bInvertVerticalMove = false;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UMetropiaInputConfig> CookingInputConfig;

	// 정차 지점까지 이 거리(2D) 안에 들어오면 도착으로 본다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane", meta=(ClampMin="1.0"))
	float LaneArrivalTolerance = 20.f;

	// 이동 입력을 넣는데도 이 시간 동안 거의 움직이지 못하면(벽 등) 자동 이동을 포기한다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane", meta=(ClampMin="0.1"))
	float LaneStallTimeout = 0.5f;

	// true면 A/D를 누르고 있는 동안 정차 지점에 도착해도 멈추지 않고 다음 지점으로 이어서 간다.
	// 키를 떼면 향하던 지점까지 가서 멈추고, 양 끝에서도 멈춘다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane")
	bool bLaneChainWhileHeld = true;

	// 키를 누른 채 정차 지점을 지나갈 때 그 지점에서 멈춰 있다가 출발하는 시간(초). 0이면 멈추지 않고 이어서 간다.
	// 멈춰 있는 동안 대상 쪽을 바라보며, 이 시간이 지나도 다 돌지 못했으면 다 돌 때까지 기다렸다가 출발한다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane", meta=(ClampMin="0.0", EditCondition="bLaneChainWhileHeld"))
	float LaneChainPauseTime = 0.1f;

	// 장사 중 A/D 자동 이동 속도 배율. 캐릭터의 기본 MaxWalkSpeed에 곱하며, 레인 이동이 끝나면 원래 값으로 복원한다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane", meta=(ClampMin="0.1"))
	float LaneWalkSpeedMultiplier = 1.5f;

	// 도착한 뒤 상호작용 대상(상자/도마) 쪽으로 몸을 돌리는 속도(도/초). 0이면 즉시 돌린다.
	UPROPERTY(EditDefaultsOnly, Category="Input|Lane", meta=(ClampMin="0.0"))
	float LaneFaceInterpSpeed = 720.f;

	// 요리 레벨 진입 시 코인 한 개를 소지금으로 환산하는 지급액. 0이면 코인만 소비한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Inventory Conversion", meta=(ClampMin="0"))
	int32 MoneyPerCoin = 1000;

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

	// 요리 레벨 복귀 시 인벤토리 아이템을 재고로 바꾸는 재료 목록. 키는 재료 아이템 액터 BP, 값은 재고 종류다.
	// 키 BP의 ItemComponent 매니페스트 ItemType과 인벤토리 아이템의 ItemType이 정확히 같을 때만 재료로 본다.
	// 비어 있으면 아이템을 지우지 않고 변환 전체를 건너뛰므로 BP에서 반드시 채워야 한다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Inventory Conversion")
	TMap<TSubclassOf<AMetropiaItemActor>, EMeropiaCookingIngredientType> IngredientByItemActor;

private:
	// 복귀 후 아이템 처리 경로만 관련 자동화 테스트에 공개한다.
	friend class FMetropiaBattleStockSuccessTest;
	friend class FMetropiaBattleStockFailureTest;
	friend class FMetropiaBattleCoinConversionTest;
	friend class FMetropiaBattleCoinUnavailableTest;
	friend class FMetropiaBattleEmptyIngredientMapTest;
	friend class FMetropiaBattleIngredientTagMatchTest;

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

	// 레인 이동 ==============================================================================
	// 이번 프레임의 A/D 입력을 처리한다. 눌린 순간에만 한 칸 이동을 시작한다(누르고 있어도 연속 이동하지 않는다).
	void HandleLaneMoveInput(const FVector2D& InputAxisVector);
	// Direction(D=+1, A=-1) 쪽 다음 정차 지점으로 자동 이동을 시작한다. 갈 곳이 없으면(양 끝 등) false.
	bool TryStartLaneMove(int32 Direction);
	// TryStartLaneMove가 고를 목표 인덱스를 이동을 시작하지 않고 미리 구한다. 갈 곳이 없으면 INDEX_NONE.
	int32 ResolveNextLaneIndex(int32 Direction) const;
	void TickLaneMove(float DeltaTime);
	void ResetLaneMoveState();

	// 레인 이동 동안만 MaxWalkSpeed를 배율만큼 올리고, 끝나면 원래 값으로 되돌린다.
	void ApplyLaneWalkSpeed();
	void RestoreLaneWalkSpeed();

	// 일반 이동(Move)과 레인 이동이 같은 좌우 기준을 쓰도록 한 곳에서 정한다. 카메라 시점의 수평 방향이다.
	FRotator GetMoveBasisRotation() const;

	// 도착 지점에서 F로 열리는 대상 쪽을 바라보게 한다.
	void BeginLaneFacing(const APawn* ControlledPawn);
	void TickLaneFacing(float DeltaTime);

	TArray<TWeakObjectPtr<ATargetPoint>> LaneStops; // 좌→우 정렬 상태
	bool bLaneMoveActive = false;
	bool bLaneMoving = false;
	int32 LaneIndex = INDEX_NONE;       // 도착해서 서 있는 정차 지점
	int32 LaneTargetIndex = INDEX_NONE; // 걸어가는 중인 정차 지점
	int32 LaneHeldSign = 0;             // 누르고 있는 A/D 방향. 떼면 0
	bool bLaneInputThisFrame = false;   // 이번 프레임에 Move 입력이 들어왔는가(뗌 감지용)
	FVector2D LaneStartDirection = FVector2D::ZeroVector; // 목표를 정한 시점의 진행 방향(지나침 판정용)
	float LaneStallTime = 0.f;
	bool bLaneChainPausing = false;     // 꾹 누르고 지나가다 정차 지점에서 잠깐 멈춰 있는 중
	float LaneChainPauseRemaining = 0.f;
	TWeakObjectPtr<UCharacterMovementComponent> LaneSpeedMovement; // 속도를 올려 둔 무브먼트. 복원 대상
	float LaneSavedWalkSpeed = 0.f;     // 올리기 전 MaxWalkSpeed
	bool bLaneFacing = false;           // 도착 후 대상 쪽으로 회전 중
	float LaneFacingYaw = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UMeropiaCookingIngredientSelectionWidget> IngredientSelectionWidget;

	UPROPERTY(Transient)
	TObjectPtr<AActor> ActiveCookingStation;

	FGameplayTag ActiveAcceptedIngredientTag;
};
