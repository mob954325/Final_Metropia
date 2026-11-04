/*
* [261102] 시야거리·식생 제거, AA 방식 선택 및 아이콘 탭 지원
* @date 2026-11-02
*/
/*
* [261030] 고급 그래픽 옵션 및 일반/고급 탭 연결
* @date 2026-10-30
*/
#include "MetropiaGraphicsQualitySubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "RHIGlobals.h"
#include "Scalability.h"
#include "UnrealClient.h"

namespace MetropiaGraphicsQuality
{
	// 내부 해상도 목표 픽셀 수(960x540). Shipping 실측(Intel UHD, Low + FXAA, 1280x720 화면): 100% 59fps, 80% 61fps, 75% 67fps, 66.7% 83fps.
	// 60fps를 여유 있게 넘는 가장 높은 화질로 잡았다. 1280x720 화면이면 75%, 1920x1080이면 50%.
	constexpr int64 TargetPixels = 960 * 540;
	constexpr float MinScreenPercentage = 50.f;
	constexpr float MaxScreenPercentage = 100.f;
	constexpr int32 LowQualityLevel = 0;
	constexpr int32 DefaultQualityLevel = 3;
	constexpr int32 FXAAMethod = 1;
	constexpr int32 BufferedOcclusionFrames = 2;

	// 자동으로 Low를 넣었다는 표시. 저장된 Low가 나중에 외장 GPU 실행까지 따라가지 않게 되돌릴 때 쓴다.
	const TCHAR* ConfigSection = TEXT("/Script/Metropia.MetropiaGraphicsQualitySubsystem");
	const TCHAR* AutoAppliedKey = TEXT("bAutoIntegratedPresetApplied");
}

static TAutoConsoleVariable<int32> CVarMetropiaAutoIntegratedPreset(
	TEXT("Metropia.Graphics.AutoIntegratedPreset"),
	1,
	TEXT("1이면 내장 그래픽에서 켜질 때 Low 품질 + 약 960x540 내부 해상도를 적용한다. 0이면 끈다."));

bool UMetropiaGraphicsQualitySubsystem::ShouldApplyIntegratedPreset(const bool bIsIntegratedGPU, const bool bEnabledByCVar)
{
	return bIsIntegratedGPU && bEnabledByCVar;
}

float UMetropiaGraphicsQualitySubsystem::ComputeIntegratedScreenPercentage(const int32 ViewportWidth, const int32 ViewportHeight)
{
	const int64 Pixels = static_cast<int64>(ViewportWidth) * ViewportHeight;
	if (Pixels <= 0)
	{
		return MetropiaGraphicsQuality::MaxScreenPercentage;
	}

	// 화면 비율은 가로·세로 둘 다에 걸리므로 픽셀 수 비율의 제곱근이다.
	const float Percentage = 100.f * FMath::Sqrt(static_cast<float>(MetropiaGraphicsQuality::TargetPixels) / static_cast<float>(Pixels));
	return FMath::Clamp(Percentage, MetropiaGraphicsQuality::MinScreenPercentage, MetropiaGraphicsQuality::MaxScreenPercentage);
}

void UMetropiaGraphicsQualitySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bool bManualSettings = false;
	if (GConfig && GConfig->GetBool(MetropiaGraphicsQuality::ConfigSection, TEXT("bManualGraphicsSettings"), bManualSettings, GGameUserSettingsIni) && bManualSettings)
	{
		int32 SavedMethod = GetAntiAliasingMethod();
		if (GConfig->GetInt(MetropiaGraphicsQuality::ConfigSection, TEXT("AntiAliasingMethod"), SavedMethod, GGameUserSettingsIni)
			&& IsAntiAliasingMethodSupported(SavedMethod))
			if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
				Variable->Set(SavedMethod, ECVF_SetByCode);
		return;
	}

	if (ShouldApplyIntegratedPreset(GRHIDeviceIsIntegrated, CVarMetropiaAutoIntegratedPreset.GetValueOnGameThread() != 0))
	{
		ApplyIntegratedPreset();
		return;
	}

	// 외장 GPU로 켜졌는데 예전에 내장 그래픽에서 자동으로 Low를 저장해 뒀으면 원래 화질로 되돌린다.
	bool bWasAutoApplied = false;
	if (GConfig && GConfig->GetBool(MetropiaGraphicsQuality::ConfigSection, MetropiaGraphicsQuality::AutoAppliedKey, bWasAutoApplied, GGameUserSettingsIni)
		&& bWasAutoApplied)
	{
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetOverallScalabilityLevel(MetropiaGraphicsQuality::DefaultQualityLevel);
			Settings->SetResolutionScaleNormalized(1.f);
			Settings->ApplyNonResolutionSettings();
			Settings->SaveSettings();
		}
		GConfig->SetBool(MetropiaGraphicsQuality::ConfigSection, MetropiaGraphicsQuality::AutoAppliedKey, false, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void UMetropiaGraphicsQualitySubsystem::Deinitialize()
{
	if (ScreenPercentageTickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(ScreenPercentageTickerHandle);
		ScreenPercentageTickerHandle.Reset();
	}
	Super::Deinitialize();
}

void UMetropiaGraphicsQualitySubsystem::ApplyIntegratedPreset()
{
	bPresetActive = true;

	// 게임 사용자 설정(메모리)에도 넣는다. 옵션에서 해상도를 바꾸면 이 값이 다시 적용되므로, 안 넣으면 Epic으로 돌아간다.
	// 저장된 사용자 설정이 아니라 지금 실제로 띄운 해상도다(명령줄 -ResX 등 포함). 창이 바뀌면 HandleViewportResized가 다시 맞춘다.
	const FIntPoint Resolution(GSystemResolution.ResX, GSystemResolution.ResY);
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetOverallScalabilityLevel(MetropiaGraphicsQuality::LowQualityLevel);
		// Low의 기본 내부 해상도 대신 화면 크기에 맞춘 값을 넣는다. 옵션의 "적용"이 이 값을 다시 쓴다.
		Settings->SetResolutionScaleValueEx(ComputeIntegratedScreenPercentage(Resolution.X, Resolution.Y));
	}
	if (GConfig)
	{
		GConfig->SetBool(MetropiaGraphicsQuality::ConfigSection, MetropiaGraphicsQuality::AutoAppliedKey, true, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.SetFromSingleQualityLevel(MetropiaGraphicsQuality::LowQualityLevel);
	Levels.ResolutionQuality = ComputeIntegratedScreenPercentage(Resolution.X, Resolution.Y);
	Scalability::SetQualityLevels(Levels);

	// 안티에일리어싱은 FXAA로. 내장 그래픽에서 TSR이 GPU 시간의 대부분을 썼다(Low+TSR 24fps → Low+FXAA 65fps).
	// r.AntiAliasingMethod는 렌더러 프로젝트 설정 우선순위라 스케일러빌리티 ini로는 못 바꾼다. 그래서 코드 우선순위로 넣는다.
	if (IConsoleVariable* AntiAliasingMethod = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
	{
		AntiAliasingMethod->Set(MetropiaGraphicsQuality::FXAAMethod, ECVF_SetByCode);
	}

	// 오클루전 질의 결과를 한 프레임 늦게 읽는다(엔진 기본 1). 내장 그래픽(D3D11)에서는 렌더 스레드가 매 프레임
	// OcclusionCull에서 RHI 스레드와 GPU를 기다렸고(보통 10ms, 느린 프레임 17ms), 이것이 끊김의 원인이었다.
	// Shipping 실측: 66.7fps / 상위 1% 25.1ms → 76.2fps / 17.7ms. 3으로 늘려도 더 나아지지 않았다.
	if (IConsoleVariable* NumBufferedOcclusionQueries = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NumBufferedOcclusionQueries")))
	{
		NumBufferedOcclusionQueries->Set(MetropiaGraphicsQuality::BufferedOcclusionFrames, ECVF_SetByCode);
	}

	// 실제 게임 화면 크기에 맞춰 내부 해상도를 계속 맞춘다(전체화면 전환, 옵션의 해상도 변경).
	// 리사이즈 이벤트만 보면 옵션의 "적용"처럼 창 크기 변화 없이 품질을 다시 덮는 경우를 놓친다. 0.5초마다 비교만 하므로 비용은 거의 없다.
	ScreenPercentageTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::TickScreenPercentage), 0.5f);

	UE_LOG(LogTemp, Log, TEXT("[GraphicsQuality] 내장 그래픽 감지: Low 품질, 내부 해상도 %.1f%% (%dx%d)"),
		Levels.ResolutionQuality, Resolution.X, Resolution.Y);
}

bool UMetropiaGraphicsQualitySubsystem::TickScreenPercentage(float DeltaTime)
{
	// 게임 화면 뷰포트만 본다. 아직 만들어지지 않았거나 크기가 0이면(최소화) 다음에 다시 본다.
	const UGameViewportClient* GameViewport = GEngine ? GEngine->GameViewport : nullptr;
	if (bPresetActive && GameViewport && GameViewport->Viewport)
	{
		const FIntPoint Size = GameViewport->Viewport->GetSizeXY();
		if (Size.X > 0 && Size.Y > 0)
		{
			ApplyScreenPercentage(Size.X, Size.Y);
		}
	}
	return true;
}

void UMetropiaGraphicsQualitySubsystem::ApplyScreenPercentage(const int32 Width, const int32 Height) const
{
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	const float NewPercentage = ComputeIntegratedScreenPercentage(Width, Height);
	if (FMath::IsNearlyEqual(Levels.ResolutionQuality, NewPercentage, 0.5f))
	{
		return;
	}
	Levels.ResolutionQuality = NewPercentage;
	Scalability::SetQualityLevels(Levels);

	// 게임 사용자 설정(메모리)도 같이 맞춘다. 옵션의 "적용"이 이 값으로 다시 덮어쓰기 때문이다.
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetResolutionScaleValueEx(NewPercentage);
	}
}

void UMetropiaGraphicsQualitySubsystem::UseManualGraphicsSettings()
{
	bPresetActive = false;
	if (ScreenPercentageTickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(ScreenPercentageTickerHandle);
		ScreenPercentageTickerHandle.Reset();
	}
	if (GConfig)
	{
		GConfig->SetBool(MetropiaGraphicsQuality::ConfigSection, TEXT("bManualGraphicsSettings"), true, GGameUserSettingsIni);
		GConfig->SetBool(MetropiaGraphicsQuality::ConfigSection, MetropiaGraphicsQuality::AutoAppliedKey, false, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

int32 UMetropiaGraphicsQualitySubsystem::GetAntiAliasingMethod()
{
	const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
	return Variable ? Variable->GetInt() : 4;
}

bool UMetropiaGraphicsQualitySubsystem::IsAntiAliasingMethodSupported(int32 Method)
{
	if (Method == 3)
	{
		const IConsoleVariable* Forward = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ForwardShading"));
		return Forward && Forward->GetInt() != 0;
	}
	return Method == 0 || Method == 1 || Method == 2 || Method == 4;
}

void UMetropiaGraphicsQualitySubsystem::SetAntiAliasingMethod(int32 Method)
{
	if (!IsAntiAliasingMethodSupported(Method)) return;
	if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
		Variable->Set(Method, ECVF_SetByCode);
	if (GConfig)
	{
		GConfig->SetInt(MetropiaGraphicsQuality::ConfigSection, TEXT("AntiAliasingMethod"), Method, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}
