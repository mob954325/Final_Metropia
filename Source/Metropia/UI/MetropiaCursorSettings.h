/*
* [261106] Project Settings에서 소프트웨어 커서 크기 배율을 조정하는 설정 추가
* @date 2026-11-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaCursorSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Cursor"))
class METROPIA_API UMetropiaCursorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 모든 소프트웨어 커서(일반 화살표·위젯 커서)에 해상도별 UI 배율과 함께 곱하는 크기 배율. 1 = 기본 크기.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Cursor",
		meta=(ClampMin="0.1", ClampMax="5.0", UIMin="0.5", UIMax="3.0"))
	float CursorScale = 1.0f;
};
