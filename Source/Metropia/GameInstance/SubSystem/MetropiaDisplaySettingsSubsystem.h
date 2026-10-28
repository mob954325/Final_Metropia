/*
* [261023] 자동 노출과 무관한 장면 밝기 배율을 게임 인스턴스에 유지
* @date 2026-10-23
*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaDisplaySettingsSubsystem.generated.h"

class FMetropiaBrightnessViewExtension;

/** @brief 레벨 전환과 설정창 종료 뒤에도 유지할 화면 밝기 설정. */
UCLASS()
class METROPIA_API UMetropiaDisplaySettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	float GetBrightness() const { return Brightness; }
	void SetBrightness(float Value);

private:
	float Brightness = 1.0f;
	TSharedPtr<FMetropiaBrightnessViewExtension, ESPMode::ThreadSafe> BrightnessViewExtension;
};
