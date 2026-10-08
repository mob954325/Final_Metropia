// Created By Gornage 2026

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaSystemMenuWidget.generated.h"

class UButton;
/**
 * @class : ESC로 열리는 시스템 메뉴 위젯
 * @detail : 재개·옵션·종료 버튼을 BindWidget으로 노출하는 액티버터블 위젯이다. (세부 동작은 블루프린트에서 확장)
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaSystemMenuWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;
	
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UButton> OptionButton;
	
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;
};
