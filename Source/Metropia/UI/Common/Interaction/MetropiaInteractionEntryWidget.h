#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "MetropiaInteractionEntryWidget.generated.h"

class UCommonActionWidget;
class UMetropiaInteractionEntryData;
class UTextBlock;
/**
 * 
 */
UCLASS()
class METROPIA_API UMetropiaInteractionEntryWidget : public UCommonUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
	// IUserObjectListEntry 인터페이스
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	// 행동이름 표현용 TextBlock
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_EntryText;
	
	// 상호작용 키 표현용 ActionWidget
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonActionWidget> CommonActionWidget_Button;
	
private:
	// 모델 참조보관
	UPROPERTY()
	TWeakObjectPtr<UMetropiaInteractionEntryData> CachedElementModel;
};
