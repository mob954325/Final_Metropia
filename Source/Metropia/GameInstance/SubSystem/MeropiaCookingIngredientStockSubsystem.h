#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MeropiaCookingIngredientStockSubsystem.generated.h"

UENUM(BlueprintType)
enum class EMeropiaCookingIngredientType : uint8
{
	None,
	Vegetable,
	Meat,
	Ectoplasm
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeropiaCookingIngredientStockChanged,
	EMeropiaCookingIngredientType, IngredientType, int32, NewCount);

/** 
 * @brief 요리 레벨 사이에서 야채, 고기, 엑토플라즘 재고를 유지한다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMeropiaCookingIngredientStockSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 게임 진행 서브시스템의 새 게임 초기화(OnProgressReset)에 맞춰 재고를 비우도록 연결한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 재고 3종과 직전 전투 결과를 초기화한다. 값이 바뀐 재료 타입만 OnStockChanged를 방송한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Ingredients")
	void ResetStock();

	UFUNCTION(BlueprintPure, Category="Cooking|Ingredients")
	int32 GetStockCount(EMeropiaCookingIngredientType IngredientType) const;

	UFUNCTION(BlueprintCallable, Category="Cooking|Ingredients")
	void AddStock(EMeropiaCookingIngredientType IngredientType, int32 Count);

	UFUNCTION(BlueprintCallable, Category="Cooking|Ingredients")
	bool TryConsumeStock(EMeropiaCookingIngredientType IngredientType, int32 Count = 1);

	// 재료 타입별 필요 개수를 모두 현재 재고로 채울 수 있는지 확인한다. 개수가 0 이하인 항목은 무시한다.
	bool HasStockForAll(const TMap<EMeropiaCookingIngredientType, int32>& Required) const;

	UPROPERTY(BlueprintAssignable, Category="Cooking|Ingredients")
	FMeropiaCookingIngredientStockChanged OnStockChanged;

	UFUNCTION(BlueprintCallable, Category="Cooking|Ingredients")
	void SetLastBattleSucceeded(bool bSucceeded) { bLastBattleSucceeded = bSucceeded; }

	// 전투 결과창이 표시될 때마다 갱신하며 요리 레벨 복귀 후 재고 전환에 사용한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Ingredients")
	bool bLastBattleSucceeded = false;

private:
	void HandleProgressReset() { ResetStock(); }

	UPROPERTY(Transient)
	int32 VegetableCount = 0;

	UPROPERTY(Transient)
	int32 MeatCount = 0;

	UPROPERTY(Transient)
	int32 EctoplasmCount = 0;
};
