#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "BattleBaseWidget.generated.h"

/**
 * 
 */

class UCanvas;
class UCommonActivatableWidget;

UCLASS()
class METROPIA_API UBattleBaseWidget : public UBaseWidget
{
	GENERATED_BODY()
	
private:
	virtual void CreateSystemMenu() override;
};
