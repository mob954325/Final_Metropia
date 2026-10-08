/**
 * @class 영업 손님목록 위젯
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "BusinessCustomerContainerWidget.generated.h"

class UListView;

UCLASS()
class METROPIA_API UBusinessCustomerContainerWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	void AddCustomerItem();
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UListView> CustomerListView;
};
