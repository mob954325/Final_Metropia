/*
* [260921] 마우스 조준 추적 활성화 책임을 전투 위젯 컨트롤러로 이동
* @date 2026-09-21
*/

// Fill out your copyright notice in the Description page of Project Settings.

#include "MetropiaCombatSystemWidgetController.h"

#include "GameFramework/PlayerController.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"

// Sets default values for this component's properties
UMetropiaCombatSystemWidgetController::UMetropiaCombatSystemWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaCombatSystemWidgetController::SetCombatChaseComponent(const bool bActive)
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	AMetropiaCharacter* MetropiaCharacter = IsValid(PlayerController)
		? Cast<AMetropiaCharacter>(PlayerController->GetPawn())
		: nullptr;
	if (!IsValid(MetropiaCharacter))
	{
		return;
	}

	if (UMetropiaCombatMouseChasing* CombatMouseChasingComponent =
		MetropiaCharacter->FindComponentByClass<UMetropiaCombatMouseChasing>())
	{
		CombatMouseChasingComponent->SetActive(bActive);
	}
}
