/*
* [260927] 게이지 종횡비 수동 크기 입력과 자동 크기 옵션 추가
* @date 2026-09-27
*/

/*
* [260927] 외부 위젯에서 채움 색상을 즉시 갱신하는 함수 추가
* @date 2026-09-27
*/

/*
* [260918] UProgressBar를 UImage 머티리얼 기반 게이지 표현으로 전환
* @date 2026-09-18
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "MetropiaGuageBar.generated.h"

class UMetropiaHealthComponent;
class UImage;
class UMaterialInstanceDynamic;

/**
 * @class : 비율 값을 이미지 머티리얼로 그려주는 공용 게이지바 위젯
 * @detail : SetValue로 목표값을 받아 타이머 보간으로 현재값을 목표값까지 부드럽게 이동시켜 이미지 머티리얼의 Progress 파라미터에 반영한다.
 * @author : 강성근
 */

UCLASS()
class METROPIA_API UMetropiaGuageBar : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable)
	void SetValue(float Value);

	// 보간 없이 곧바로 값을 맞춘다. 풀에서 되살아난 적의 체력바처럼 "채워지는 모습"을 보이면 안 될 때 쓴다. ( 261022 )
	UFUNCTION(BlueprintCallable)
	void SetValueImmediate(float Value);

	UFUNCTION(BlueprintPure)
	float GetValue() const;

	UFUNCTION(BlueprintCallable)
	void SetFillColor(FLinearColor InFillColor);

	// 채움 색 (머티리얼 FillColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Style")
	FLinearColor FillColor = FLinearColor::Red;

	// 배경 색 (머티리얼 BGColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Style")
	FLinearColor BGColor = FLinearColor::Black;

	// 외곽선 색 (머티리얼 OutlineColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Style")
	FLinearColor OutlineColor = FLinearColor::Black;

	// 모서리 부드러움 (머티리얼 Smooth 스칼라 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Style")
	float Smooth = 0.01f;

	// 외곽선 두께 (머티리얼 OutlineThick 스칼라 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Style")
	float OutlineThick = 0.03f;

	// 기존 이미지 슬롯 크기로 종횡비를 계산할지 선택합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Size")
	bool bAutoSize = true;

	// 수동 모드에서 AspectRatio 계산에 사용할 크기입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Size", meta = (EditCondition = "!bAutoSize", ClampMin = "0.01"))
	float Width = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guage|Size", meta = (EditCondition = "!bAutoSize", ClampMin = "0.01"))
	float Height = 100.0f;

private:
	void StartGuageInterpolationTimer();
	void StopGuageInterpolationTimer();
	void UpdateGuageInterpolation();
	void ApplyGuagePercent(float Value);
	void ApplyGuageMaterialStyle();
	void UpdateGuageAspectRatio();
	float GetGuageInterpolationTimerInterval() const;
	float GetGuageSnapTolerance() const;

	static const FName ProgressParam;
	static const FName AspectRatioParam;
	static const FName FillColorParam;
	static const FName BGColorParam;
	static const FName OutlineColorParam;
	static const FName SmoothParam;
	static const FName OutlineThickParam;

	UPROPERTY(EditAnywhere, Category = "Guage|Animation", meta = (ClampMin = "0.0"))
	float GuageSpeed = 8.0f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> GuageImage;

	// 이미지 브러시에서 생성한 동적 머티리얼 인스턴스입니다.
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GuageMID;

	float CurrentValue = 0.0f;
	float TargetValue = 0.0f;

	FTimerHandle GuageInterpolationTimerHandle;
};
