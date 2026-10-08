/**
 * @class 영업 음식컨테이너에 쓰는 리스트뷰
 * @details 따로 만들지않으면 위젯별로 각자 이벤트를 생성하여 범용성이 없다 판단하고 리스트뷰만 모듈화 시키기로 결정함.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "BusinessFoodListViewBase.generated.h"

class UBusinessItemWrapperBase;
class UCommonListView;

UCLASS()
class METROPIA_API UBusinessFoodListViewBase : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	void DropSuccessHandler();
	[[nodiscard]] bool HandleDropOperation(UDragDropOperation* InOperation);
	
	UFUNCTION(BlueprintCallable)
	void AddItem(UBusinessItemWrapperBase* ItemWrapper);
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCommonListView> FoodListView;
	
private:
	void AddIngredient(UBusinessItemWrapperBase* ItemWrapper);
	void AddFood(UBusinessItemWrapperBase* ItemWrapper);
	
	void DragDetectedHandler(UObject* Object);
	void DragCancelledHandler(const FDragDropEvent& DragDropEvent);
	
	UPROPERTY()
	TObjectPtr<UBusinessItemWrapperBase> DraggingItemObject;
	
	FDelegateHandle DragDetectHandle;
	FDelegateHandle DragCancelledHandle;
	
	bool IsDragged = false;
	int32 DragCount = 1;
};
