/**
 * @class : 음식, 아이템 세부설명 위젯
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaFoodDetailWidget.generated.h"

class UImage;
class UTextBlock;

UCLASS()
class METROPIA_API UMetropiaFoodDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	//TODO::Item 구조체를 받아와서 자동으로 갱신하는 방법도 생각중
	//bool SetItem(UItem* Item); 
	
	void SetNameText(FText& ItemName);
	void SetDescriptionText(FText& Description);
	void SetImage(UTexture2D* ItemImage);
	
protected:
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultNameText;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ResultIconImage;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultDescriptionText;
};
