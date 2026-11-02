/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261027] 재료 타입별 주문 재료 아이콘 배경 Brush 색상 적용
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaIngredientEntryWidget.generated.h"


/**
 * @details 재료 엔트리 위젯
 * @authors 강성근
 */
class UImage;
class UMetropiaItemBackgroundColorDataAsset;
UCLASS()
class METROPIA_API UMetropiaIngredientEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

	
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_IngredientIcon;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_IngredientIcon_BG;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|Ingredients")
	TObjectPtr<UMetropiaItemBackgroundColorDataAsset> ItemBackgroundColors;
};
