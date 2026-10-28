/*
* [261006] 아이콘 우측 하단에 보유 재고 개수를 표시하는 월드 아이콘 위젯 추가
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCookingStockIconWidget.generated.h"

class UTextBlock;

/**
 * @brief 아이콘과 함께 보유 재고 개수를 우측 하단에 표시하는 월드 아이콘 위젯
 * @author 강성근
 * @date 2026-10-06
 * @details 개수 값은 UMeropiaCookingIngredientStockSubsystem 재고를 가진 스포너가 SetStockCount로 전달한다.
 */
UCLASS()
class METROPIA_API UMetropiaCookingStockIconWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character Icon")
	void SetStockCount(int32 InCount);

	UFUNCTION(BlueprintCallable, Category = "Character Icon")
	void SetStockCountVisible(bool bInVisible);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StockCountText;
};
