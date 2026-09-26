/*
* [260923] 주문 목록 재생성 없이 스트레스 게이지만 갱신하는 함수 추가
* @date 2026-09-23
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaOrderEntryWidget.generated.h"

/**
 * @details 주문목록 엔트리위젯
 * @authors 강성근
 */

class UCommonListView;
class UMetropiaGuageBar;
class UImage;
UCLASS()
class METROPIA_API UMetropiaOrderEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	void UpdateStressValue(float StressValue);
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_FoodIcon;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaGuageBar> GuageBar_Stress;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Ingredients;
};
