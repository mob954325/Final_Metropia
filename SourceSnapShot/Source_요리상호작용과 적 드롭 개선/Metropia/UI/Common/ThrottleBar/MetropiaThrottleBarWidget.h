/*
* [260812] 범용 원형 스로틀바 뷰 모델 작성: 스타일/아웃라인/Progress 보간 추가
*/

/**
 * @class : 원형 스로틀(프로그레스) 바 공용 뷰 위젯
 * @details :
 *		- OutlineThickness만큼 Image_ProgressBar의 링을 안쪽으로 깎아, 바깥에 남는 Image_BG를 아웃라인으로 쓴다.
 *		  머티리얼에 아웃라인 전용 색이 없으므로 BGColor가 배경 겸 아웃라인 색이다.
 *		- 스타일은 NativePreConstruct에서 적용해 에디터 디자이너에서도 즉시 보인다.
 *		- 데이터 소스를 직접 조회하지 않는 순수 뷰다. 진행도는 외부 컨트롤러가 SetProgress로 밀어넣는다.
 * @date 2026-08-12
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "MetropiaThrottleBarWidget.generated.h"

class UImage;
class UMaterialInstanceDynamic;

UCLASS()
class METROPIA_API UMetropiaThrottleBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 링 바깥 반지름 (Image_BG 머티리얼의 Radius). Image_ProgressBar는 여기서 OutlineThickness만큼 줄어든다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Style", meta=(ClampMin="0.0"))
	float Radius = 0.4f;

	// 링 폭 (Image_BG 머티리얼의 Thickness). Image_ProgressBar는 여기서 OutlineThickness의 2배만큼 줄어든다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Style", meta=(ClampMin="0.0"))
	float Thickness = 0.1f;

	// 아웃라인 두께. Image_ProgressBar 링을 안쪽으로 깎아 바깥에 남은 Image_BG가 테두리로 보이게 한다. 0이면 아웃라인 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Style", meta=(ClampMin="0.0"))
	float OutlineThickness = 0.0f;

	// 배경 겸 아웃라인 색 (Image_BG 머티리얼의 FillColor)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Style")
	FLinearColor BGColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);

	// 채움 색 (Image_ProgressBar 머티리얼의 FillColor)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Style")
	FLinearColor FillColor = FLinearColor::White;

	// 목표 진행도(0~1). 디자이너에서 넣은 값이 프리뷰이자 런타임 초기값이 된다. 런타임 변경은 SetProgress로 한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Progress = 1.0f;

	// 목표 진행도를 설정한다. bInterpolate에 따라 보간 또는 즉시 반영된다
	UFUNCTION(BlueprintCallable, Category="Metropia|ThrottleBar")
	void SetProgress(float InProgress);

	// 목표 진행도를 반환한다 (보간 중인 표시값이 아니다)
	UFUNCTION(BlueprintPure, Category="Metropia|ThrottleBar")
	float GetProgress() const;

	// 켜면 SetProgress가 목표값까지 보간한다. 끄면 즉시 반영한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Animation")
	bool bInterpolate = true;

	// 보간 속도 (FInterpTo). 0 이하면 보간 없이 즉시 반영한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|ThrottleBar|Animation", meta=(ClampMin="0.0"))
	float InterpSpeed = 8.0f;

	// 아웃라인 두께만큼 안쪽으로 깎은 Image_ProgressBar용 Thickness를 계산한다.
	static void CalcProgressRingGeometry(float InThickness, float InOutlineThickness, float& OutThickness);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeDestruct() override;

	// 백그라운드 이미지 머터리얼
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_BG;

	// 스로틀바 이미지 머터리얼
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_ProgressBar;

private:
	// 두 이미지 브러시에서 동적 머티리얼 인스턴스를 확보한다. 이미 있으면 그것을 그대로 쓴다
	void CacheMaterials();

	// Radius / Thickness / 색을 두 MID에 적용한다. Image_ProgressBar는 아웃라인만큼 깎은 파생값을 받는다
	void ApplyStyle();

	// 현재 표시값(DisplayProgress)을 Image_ProgressBar MID의 Progress 파라미터에 적용한다
	void ApplyProgress();

	void StartInterpolationTimer();
	void StopInterpolationTimer();

	// 타이머 콜백. DisplayProgress를 Progress까지 FInterpTo로 옮기고 도달하면 타이머를 끈다
	void UpdateInterpolation();

	// Image_BG 브러시에서 생성한 동적 머티리얼 인스턴스
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BGMID;

	// Image_ProgressBar 브러시에서 생성한 동적 머티리얼 인스턴스
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ProgressMID;

	// 화면에 실제 적용 중인 진행도
	float DisplayProgress = 0.0f;

	FTimerHandle InterpolationTimerHandle;
};
