/*
* [261106] 테두리 없는 전체화면에서 해상도 배율 × 고급 렌더 해상도로 최종 내부 해상도 결정
* @date 2026-11-06
*/
/*
* [261102] 시야거리·식생 제거, AA 방식 선택 및 아이콘 탭 지원
* @date 2026-11-02
*/
/*
* [261030] 고급 그래픽 옵션 및 일반/고급 탭 연결
* @date 2026-10-30
*/
/*
* [261019] 내장 그래픽에서 60fps가 나오도록 그래픽 품질을 자동으로 맞추는 서브시스템
*/

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaGraphicsQualitySubsystem.generated.h"

/**
 * @brief 내장 그래픽(Intel UHD 등)에서 켜지면 Low 품질 + 약 960x540 내부 해상도를 적용한다
 * @details
 *		Shipping 실측(Intel UHD, DungeonTest 조준, 1280x720): 기본(Epic) 9.9fps → Low + FXAA 75% 67fps.
 *		안티에일리어싱은 FXAA로 바꾼다. TSR이 내장 그래픽에서 GPU 시간의 대부분을 썼다(Low+TSR 24fps).
 *		r.AntiAliasingMethod는 렌더러 프로젝트 설정 우선순위라 스케일러빌리티 ini로는 바뀌지 않아 코드에서 넣는다.
 *		오클루전 질의 결과는 한 프레임 늦게 읽는다(r.NumBufferedOcclusionQueries=2). 렌더 스레드가 GPU를 기다리던 끊김이 줄었다.
 *
 *		외장 GPU에서는 아무것도 바꾸지 않는다(기본 화면 유지). 저장하지 않고 실행할 때마다 판단하므로,
 *		GPU가 둘인 노트북에서 외장 GPU로 켜면 원래 화질이 나온다.
 *		끄려면 Metropia.Graphics.AutoIntegratedPreset 0.
 * @note 해상도 배율 × 고급 렌더 해상도 곱셈은 GPU 종류와 관계없이 항상 적용한다.
 */
UCLASS()
class METROPIA_API UMetropiaGraphicsQualitySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void UseManualGraphicsSettings();
	static int32 GetAntiAliasingMethod();
	static bool IsAntiAliasingMethodSupported(int32 Method);
	void SetAntiAliasingMethod(int32 Method);

	// 내장 그래픽 프리셋을 적용할지. 월드 없이 테스트한다.
	static bool ShouldApplyIntegratedPreset(bool bIsIntegratedGPU, bool bEnabledByCVar);

	// 화면 크기에서 내부 해상도 비율(%). 픽셀 수를 약 960x540로 맞추고, 50~100%로 자른다. 월드 없이 테스트한다.
	static float ComputeIntegratedScreenPercentage(int32 ViewportWidth, int32 ViewportHeight);

	// 해상도 옵션으로 정해지는 렌더 배율(0~1). 선택 해상도 픽셀 수 / 실제 화면 픽셀 수의 제곱근이며, 선택 해상도가 화면 이상이면 1.
	static float ComputeResolutionRenderScale(const FIntPoint& SelectedResolution, const FIntPoint& ViewportSize);

	/* @Briefs 고급 옵션 렌더 해상도 × 해상도 배율을 r.ScreenPercentage에 넣는다
	 * @Details 두 값은 별개로 저장한다. 고급 옵션 값은 게임 사용자 설정(sg.ResolutionQuality)에 그대로 두고, 곱한 결과만 화면 비율에 쓴다. */
	static void ApplyCombinedScreenPercentage();

	// 지금 내장 그래픽 프리셋이 적용돼 있는지.
	UFUNCTION(BlueprintPure, Category="Metropia|Graphics")
	bool IsIntegratedPresetActive() const { return bPresetActive; }

private:
	void ApplyIntegratedPreset();
	bool TickScreenPercentage(float DeltaTime);
	void ApplyScreenPercentage(int32 Width, int32 Height) const;
	// 게임 뷰포트 크기와 렌더 기준 해상도. 테두리 없는 전체화면이면 기준은 옵션의 선택 해상도, 그 외에는 뷰포트 크기다.
	static bool GetGameViewportResolution(FIntPoint& OutViewportSize, FIntPoint& OutRenderResolution);

	bool bPresetActive = false;
	FTSTicker::FDelegateHandle ScreenPercentageTickerHandle;
};
