/*
* [260921] 마우스 조준 추적 활성화 책임을 전투 위젯 컨트롤러로 이동
* @date 2026-09-21
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCombatSystemWidgetController.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCombatSystemWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UMetropiaCombatSystemWidgetController();

	// 마우스 포인터를 따라 캐릭터가 회전하는 전투 컴포넌트 활성 여부를 설정한다
	UFUNCTION(BlueprintCallable)
	void SetCombatChaseComponent(bool bActive);
};
