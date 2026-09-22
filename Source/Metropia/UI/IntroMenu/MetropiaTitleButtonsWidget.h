/*
* [260921] 타이틀 버튼 View에서 입력 처리와 시퀀스 모델 생성 책임 분리
* @date 2026-09-21
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaTitleButtonsWidget.generated.h"

class UButton;

/**
 * @class : 타이틀 버튼 View
 * @detail : 버튼 위젯 참조를 보관하고, 소유 PlayerController의 컨트롤러에 초기화를 위임한다.
 * @note 기존 시작·설정·크레딧·종료 버튼의 Hover·Click 상호작용 처리는 IntroButtonController에 위임한다.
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

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> SettingButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> CreditButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> ExitButton;
};
