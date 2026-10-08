#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaActivatableInventory.generated.h"

/**
 * @authors 강성근
 * @details 인벤토리 Activatable클래스 위젯입니다. 인풋, 뷰포트 분리가 자동으로 됩니다.
 */

class UMetropiaInventorySpatialWidget;
class UInv_LootWindow;
UCLASS()
class METROPIA_API UMetropiaActivatableInventory : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UInv_LootWindow> WBP_InventoryLoot;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaInventorySpatialWidget> WBP_InventorySpatial;
};
