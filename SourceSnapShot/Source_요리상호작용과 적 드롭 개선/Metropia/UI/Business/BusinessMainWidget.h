/**
* @class : 경영 메인위젯 클래스입니다
 * @authors : 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "BusinessMainWidget.generated.h"

class UCommonActivatableWidgetStack;
class UBaseWidget;

UCLASS()
class METROPIA_API UBusinessMainWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	void SetBaseWidget(UBaseWidget* Widget);
	
	UFUNCTION(BlueprintCallable)
	UBaseWidget* GetBaseWidget();
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> CommonActivatableWidgetStack;
	
	UPROPERTY(BlueprintReadOnly, Category="Widget")
	TObjectPtr<UBaseWidget> BaseWidgetRef;
	
};
