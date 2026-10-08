/**
* @class : 경영 인벤토리의 아이템슬롯을 표현하는 ObjectListEntry 입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "RecipeItemSlot.generated.h"

class UTextBlock;
class UImage;

UCLASS()
class METROPIA_API URecipeItemSlot : public UCommonButtonBase, public IUserObjectListEntry
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ItemIcon;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCount;
	
public:
	void NativeOnListItemObjectSet(UObject* ListItemObject) override;
};
