// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaTitleButtonsWidget.generated.h"

class UButton;

/**
 * @class : 타이틀 화면의 메뉴 버튼들을 담는 위젯
 * @detail : 시작·설정·크레딧·종료 버튼의 Hover·Click 이벤트에 바인딩해 상호작용을 처리한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaTitleButtonsWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> StartButton;

	UPROPERTY(BlueprintReadOnly,meta = (BindWidget))
	TObjectPtr<UButton> SettingButton;

	UPROPERTY(BlueprintReadOnly,meta = (BindWidget))
	TObjectPtr<UButton> CreditButton;

	UPROPERTY(BlueprintReadOnly,meta = (BindWidget))
	TObjectPtr<UButton> ExitButton;

private:
	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonClicked();
	
};
