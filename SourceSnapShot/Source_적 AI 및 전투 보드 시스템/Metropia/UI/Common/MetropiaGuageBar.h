// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "MetropiaGuageBar.generated.h"

class UMetropiaHealthComponent;
class UProgressBar;
class UMetropiaGuageManageComponent;

/**
 * @class : 비율 값을 프로그레스바로 그려주는 공용 게이지바 위젯
 * @detail : SetValue로 목표값을 받아 타이머 보간으로 현재값을 목표값까지 부드럽게 이동시켜 프로그레스바에 반영한다.
 * @author : 강성근
 */

UCLASS()
class METROPIA_API UMetropiaGuageBar : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable)
	void SetValue(float Value);

	UFUNCTION(BlueprintPure)
	float GetValue() const;

private:
	void StartGuageInterpolationTimer();
	void StopGuageInterpolationTimer();
	void UpdateGuageInterpolation();
	void ApplyGuagePercent(float Value);
	float GetGuageInterpolationTimerInterval() const;
	float GetGuageSnapTolerance() const;

	UPROPERTY(EditAnywhere, Category = "Guage|Animation", meta = (ClampMin = "0.0"))
	float GuageSpeed = 8.0f;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> GuageBar;

	float CurrentValue = 0.0f;
	float TargetValue = 0.0f;

	FTimerHandle GuageInterpolationTimerHandle;
};
