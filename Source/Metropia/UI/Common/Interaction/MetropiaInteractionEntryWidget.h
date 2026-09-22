#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "MetropiaInteractionEntryWidget.generated.h"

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
	
private:
	// 모델 참조보관
	UPROPERTY()
	TWeakObjectPtr<UMetropiaInteractionEntryData> CachedElementModel;
};
