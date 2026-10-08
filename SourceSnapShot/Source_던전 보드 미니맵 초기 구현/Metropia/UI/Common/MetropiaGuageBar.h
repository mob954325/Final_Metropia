// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaGuageBar.generated.h"

class UMetropiaHealthComponent;
class UProgressBar;
class UMetropiaGuageManageComponent;

/*
 * 이 위젯은 공통 리소스 컴포넌트를 받아서
 * 현재 비율을 그려주는 공용 게이지바다.
 */

UCLASS()
class METROPIA_API UMetropiaGuageBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly)
	TObjectPtr<UProgressBar> GuageBar;
};
