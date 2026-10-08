/**
 * @class 영업에 사용되는 음식 엔트리위젯
 * @details 왜 따로 만들었냐면 기존 인벤토리에 사용하는 엔트리위젯과 디자인이 다르기때문
 * @authors 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "BusinessCustomerEntryWidget.generated.h"

//class UFoodContainerItemObject;
class UTextBlock;
class UImage;

UCLASS()
class METROPIA_API UBusinessCustomerEntryWidget
	: public UCommonUserWidget
	, public IUserObjectListEntry
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> CustomerProfileImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CustomerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CustomerPreferFoodText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CustomerJobText;
	
private:
	// TODO::손님정보 U오브젝트 만들기
	// UPROPERTY()
	// TObjectPtr<UFoodContainerItemObject> CustomerItemObject;
};
