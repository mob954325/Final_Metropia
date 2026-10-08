/**
* @authors 강성근
 * @details 역명을 표현하는 위젯입니다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaStationName.generated.h"

class UTextBlock;

UCLASS()
class METROPIA_API UMetropiaStationName : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void SetCurrText(const FText& Text);
	void SetPrevText(const FText& Text);
	void SetNextText(const FText& Text);
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_CurrName;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_PrevName;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_NextName;
	
private:
	void SetText(UTextBlock* TextWidget, const FText& Text);
	
};
