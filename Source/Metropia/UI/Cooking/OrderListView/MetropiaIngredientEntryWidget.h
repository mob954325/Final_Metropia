#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaIngredientEntryWidget.generated.h"


/**
 * @details 재료 엔트리 위젯
 * @authors 강성근
 */
class UImage;
UCLASS()
class METROPIA_API UMetropiaIngredientEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

	
protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_IngredientIcon;
};
