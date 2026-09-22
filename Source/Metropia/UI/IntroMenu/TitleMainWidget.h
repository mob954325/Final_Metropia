#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "TitleMainWidget.generated.h"

class UMetropiaTitleButtonsWidget;
class UCommonActivatableWidget;

/**
 * @details 타이틀 전용 메인위젯
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UTitleMainWidget : public UBaseWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaTitleButtonsWidget> TitleButtons;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UCommonActivatableWidget> TitleLogoWidget;
};
