// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "BusinessFoodEntryWidget.generated.h"

class UBusinessFoodWrapper;
class UBusinessFoodListViewBase;
class UDragDropOperation;
class UTextBlock;
class UImage;
/**
 * @class : 음식 리스트의 개별 항목 위젯
 * @detail : 지정된 음식 래퍼로 아이콘·태그·수량을 갱신하고, 드롭을 받아 항목 이동을 처리한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UBusinessFoodEntryWidget
	: public UCommonUserWidget
	, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	UFUNCTION(BlueprintCallable)
	void UpdateEntry();

protected:
	virtual bool NativeOnDrop(
		const FGeometry& InGeometry,
		const FDragDropEvent& InDragDropEvent,
		UDragDropOperation* InOperation
	) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> FoodIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> FoodTagIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AmountText;

private:
	UBusinessFoodListViewBase* GetOwnerFoodListViewBase() const;

	UPROPERTY()
	TObjectPtr<UBusinessFoodWrapper> FoodItemObject;
	
	ESlateVisibility CachedVisibility = ESlateVisibility::Visible;
	bool bCollapsedByItemCount = false;
};
