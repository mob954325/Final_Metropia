/*
* [261023] 최종 색보정 Gain에 밝기를 곱해 자동 노출 설정에 관계없이 장면 밝기 적용
* @date 2026-10-23
*/

#include "MetropiaDisplaySettingsSubsystem.h"

#include "Engine/World.h"
#include "SceneView.h"
#include "SceneViewExtension.h"

/** @brief 기존 카메라·볼륨 색보정 결과에 사용자의 밝기 배율만 추가한다. */
class FMetropiaBrightnessViewExtension : public FSceneViewExtensionBase
{
public:
	FMetropiaBrightnessViewExtension(const FAutoRegister& AutoRegister, UMetropiaDisplaySettingsSubsystem* InSettings)
		: FSceneViewExtensionBase(AutoRegister), Settings(InSettings)
	{
	}

	virtual void BeginRenderViewFamily(FSceneViewFamily& ViewFamily) override
	{
		const UMetropiaDisplaySettingsSubsystem* DisplaySettings = Settings.Get();
		if (!DisplaySettings)
		{
			return;
		}

		for (const FSceneView* View : ViewFamily.Views)
		{
			if (View && !View->bIsSceneCapture)
			{
				FPostProcessSettings& PostProcess = const_cast<FSceneView*>(View)->FinalPostProcessSettings;
				const float Brightness = DisplaySettings->GetBrightness();
				PostProcess.ColorGain.X *= Brightness;
				PostProcess.ColorGain.Y *= Brightness;
				PostProcess.ColorGain.Z *= Brightness;
			}
		}
	}

protected:
	virtual bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
	{
		const UMetropiaDisplaySettingsSubsystem* DisplaySettings = Settings.Get();
		const UWorld* World = Context.GetWorld();
		return DisplaySettings && World && World->IsGameWorld() && World == DisplaySettings->GetWorld();
	}

private:
	TWeakObjectPtr<UMetropiaDisplaySettingsSubsystem> Settings;
};

void UMetropiaDisplaySettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BrightnessViewExtension = FSceneViewExtensions::NewExtension<FMetropiaBrightnessViewExtension>(this);
}

void UMetropiaDisplaySettingsSubsystem::Deinitialize()
{
	BrightnessViewExtension.Reset();
	Super::Deinitialize();
}

void UMetropiaDisplaySettingsSubsystem::SetBrightness(float Value)
{
	if (FMath::IsFinite(Value))
	{
		Brightness = FMath::Clamp(Value, 0.5f, 2.0f);
	}
}
