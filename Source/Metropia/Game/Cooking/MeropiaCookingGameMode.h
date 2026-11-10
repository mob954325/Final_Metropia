/*
* [261109] TryCompleteGameAfterBusiness 판정 기준에 벽 교체 비용 반영 설명 추가
* @date 2026-11-09
* [261106] 실제 영업 종료 시 정산 후 퀘스트 이벤트를 한 번 통지
* @date 2026-11-06
* [261022] 게임 완료 확정과 진행 초기화를 분리(TryCompleteGameAfterBusiness / FinishGameCompletion)
* [261020] 플레이 테스트용 재료 재고 999 채우기 옵션(bUnlimitedIngredientStock) 추가
* [261020] 요리 레벨의 상호작용 DT 초기화 컴포넌트(InteractionDataInitializerComponent) 제거
* [261016] 주문 UI에서 카탈로그의 요리 이름을 조회하는 함수 추가
* [261006] 요리 레벨에서도 DT_InteractionData가 적용되도록 상호작용 DT 초기화 컴포넌트 추가
* @date 2026-10-06
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Metropia/Actor/Cooking/MetropiaCookingOrderType.h"
#include "MeropiaCookingGameMode.generated.h"

class UMeropiaCookingClockSubsystem;
class UMetropiaGameProgressSubsystem;
class UDataTable;
class UMetropiaCookingCoinRewardComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCookingMoneyChanged, int32, NewMoney, int32, Delta);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCookingScoreChanged, int32, NewScore, int32, Delta);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameLimitTimerEnd);

/**
 * @brief 요리 레벨 진행(점수, 하루 시간 경과)을 담당하는 GameMode
 * @details 날짜/시각 자체는 UMeropiaCookingClockSubsystem이 들고 있고(레벨을 나가도 유지되어야 하므로),
 *          이 클래스는 그 시계를 실제로 굴리는 타이머만 담당한다.
 */
UCLASS()
class METROPIA_API AMeropiaCookingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMeropiaCookingGameMode();
	virtual void PostInitializeComponents() override;

	virtual void StartPlay() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category="Cooking|Score")
	void AddScore(int32 Amount);

	UFUNCTION(BlueprintPure, Category="Cooking|Score")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintCallable, Category="Cooking|Money")
	void SetMoney(int32 NewMoney);

	/** 코인별 확정 판매 보상과 흡수 완료 시의 지급을 관리한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|CoinReward")
	TObjectPtr<UMetropiaCookingCoinRewardComponent> CoinRewardComponent;

	// 영업 시작 시 메뉴 순서대로 실적을 초기화하고 성공한 판매만 기록한다.
	void ResetItemSales(const TArray<FMetropiaCookingOrderDef>& Orders);
	void RecordItemSale(FName ItemId, int32 SalePrice);
	const TArray<FMetropiaCookingItemSales>& GetItemSales() const { return ItemSales; }

	UFUNCTION(BlueprintPure, Category="Cooking|Money")
	int32 GetMoney() const;

	UFUNCTION(BlueprintPure, Category="Cooking|Progress")
	UMetropiaGameProgressSubsystem* GetProgressSubsystem() const;

	UFUNCTION(BlueprintPure, Category="Cooking|Progress")
	int32 GetCompletionTargetMoney() const { return CompletionTargetMoney; }

	UFUNCTION(BlueprintPure, Category="Cooking|Progress")
	int32 GetAdditionalTargetMoney() const { return AdditionalTargetMoney; }

	// 결과창의 영업 종료 버튼에서 호출해 게임 완료를 확정한다. 소지금과 진행 정보는 유지하며,
	// 완료 연출이 끝난 뒤 FinishGameCompletion으로 초기화한다.
	// 벽 교체가 아직 처리되지 않았고 이번에 대기 상태가 되면 비용 차감 뒤 잔액(목표액 + 벽 교체 비용 이상)으로 판정한다.
	bool TryCompleteGameAfterBusiness();

	// 영업 종료 정산 후 호출한다. 결과창을 닫기 전에도 퀘스트 분기를 확정하며 같은 영업은 한 번만 통지한다.
	void NotifyBusinessFinished();

	// 완료 연출이 끝났을 때 호출해 소지금과 진행 정보를 새 게임 상태로 초기화한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void FinishGameCompletion();

	UFUNCTION(BlueprintPure, Category="Cooking|Money")
	int32 FindItemPrice(FName ItemId) const;

	FText FindItemName(FName ItemId) const;

	UPROPERTY(BlueprintAssignable, Category="Cooking|Money")
	FOnCookingMoneyChanged OnMoneyChanged;

	UPROPERTY(BlueprintAssignable, Category="Cooking|Score")
	FOnCookingScoreChanged OnScoreChanged;

	// 날짜/시각을 보관하는 서브시스템. GameInstance가 없는 상황(테스트 등)에서는 nullptr.
	UFUNCTION(BlueprintPure, Category="Cooking|Clock")
	UMeropiaCookingClockSubsystem* GetClockSubsystem() const;

	// 시계 타이머를 (재)시작한다. BeginPlay가 호출하며, 컷신/치트에서 직접 제어할 수 있도록 공개한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void StartClock();

	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void StopClock();

protected:
	// 소지금이 이 금액 이상이면 영업 종료 버튼에서 게임 완료를 처리한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Progress", meta=(ClampMin="0"))
	int32 CompletionTargetMoney = 150000;

	// 영업 종료 시 소지금이 이 금액 이상이면 추가 목표 연출을 한 번 재생한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Progress", meta=(ClampMin="0"))
	int32 AdditionalTargetMoney = 80000;

	// 게임 내 하루(24시간)가 흐르는 데 걸리는 현실 시간(초). 0 이하로 두면 시계를 굴리지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="0.0"))
	float RealSecondsPerGameDay = 600.f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="0", ClampMax="23"))
	int32 OpenHour = 9;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock", meta=(ClampMin="1", ClampMax="24"))
	int32 CloseHour = 18;

	// 레벨에 들어올 때마다 시각을 그날 00:00으로 되돌린다. 날짜(일차)는 그대로 유지된다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Clock")
	bool bResetTimeOfDayOnLevelStart = true;

	UPROPERTY(EditDefaultsOnly, Category="Cooking")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

	// 플레이 테스트용. 켜면 BeginPlay에서 모든 재료 재고를 999개로 채운다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Debug")
	bool bUnlimitedIngredientStock = false;

private:		
	UPROPERTY(VisibleAnywhere, Category="Cooking|Score")
	int32 Score = 0;

	UPROPERTY(Transient)
	TArray<FMetropiaCookingItemSales> ItemSales;

	// 다음 영업의 실적 초기화 시 해제한다. 결과창 종료 버튼에서의 중복 통지를 막는다.
	bool bBusinessFinishedNotified = false;

	FMetropiaCookingItemSales& FindOrAddItemSales(FName ItemId);

	FTimerHandle ClockTimerHandle;

	void FillIngredientStockForPlayTest() const;
};
