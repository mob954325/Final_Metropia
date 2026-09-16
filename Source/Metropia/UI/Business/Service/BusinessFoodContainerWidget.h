// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "BusinessFoodContainerWidget.generated.h"

class UBusinessFoodListViewBase;
struct FBusinessFoodData;
class UBusinessStorageController;
class UCommonListView;
class UBusinessFoodWrapper;

/**
 * @class : 판매 가능한 음식 목록을 보여주는 컨테이너 위젯
 * @detail : 창고 컨트롤러의 음식 데이터를 리스트뷰로 갱신하고, 항목 드래그 감지 시 드래그드롭 조작을 시작한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UBusinessFoodContainerWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
protected:
	UFUNCTION(BlueprintCallable, Category="BusinessFoodContainerWidget|ListView")
	void UpdateFoodContainer(UBusinessStorageController* StorageController);
	
	UFUNCTION(BlueprintCallable, Category="BusinessFoodContainerWidget|ListView")
	bool HandleFoodItemDragDetected(UObject* Item, UDragDropOperation* InOperation);
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBusinessFoodListViewBase> FoodContainerListView;
	
private:
	void AddItem(UBusinessFoodWrapper* FoodWrapper) const;
};
