// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "BusinessFoodDragVisualWidget.generated.h"

class UBusinessFoodWrapper;
class UImage;
/**
 * @class : 음식 드래그 시 커서를 따라다니는 비주얼 위젯
 * @detail : 리스트 아이템으로 지정된 음식 래퍼에서 아이콘을 받아 드래그 중 표시할 이미지를 세팅한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UBusinessFoodDragVisualWidget
	: public UCommonUserWidget
	, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> FoodIconImage;
};