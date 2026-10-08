// Created By Gornage 2026

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaSystemMenuWidget.generated.h"

class UButton;
/**
 * ESC 누르면 나오는 위젯입니다.
 * 뭐 없음 아직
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
