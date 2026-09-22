/*
* [260921] 타이틀 버튼 이벤트 바인딩을 인트로 전용 컨트롤러에 위임
* @date 2026-09-21
*/

// Fill out your copyright notice in the Description page of Project Settings.

#include "MetropiaTitleButtonsWidget.h"

#include "Metropia/Components/UI/Intro/MetropiaIntroButtonController.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Player/Intro/MetropiaIntroPlayerController.h"

void UMetropiaTitleButtonsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// PC 받아오기
	AMetropiaIntroPlayerController* IntroPlayerController = Cast<AMetropiaIntroPlayerController>(GetOwningPlayer());
	if (!IsValid(IntroPlayerController))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("Owning PlayerController is not AMetropiaIntroPlayerController"));
		return;
	}

	// Controller 받아오기
	UMetropiaIntroButtonController* IntroButtonController = IntroPlayerController->GetIntroButtonController();
	if (!IsValid(IntroButtonController))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("IntroButtonController is not valid"));
		return;
	}

	// Controller 초기화
	IntroButtonController->Initialize(this, StartButton.Get(), SettingButton.Get(), CreditButton.Get(), ExitButton.Get());
}
