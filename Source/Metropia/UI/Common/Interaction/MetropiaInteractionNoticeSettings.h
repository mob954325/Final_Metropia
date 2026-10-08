/*
* [261006] RowName만으로 알림 효과를 찾기 위한 공용 DT 설정
* [261006] RowName만으로 알림 문구를 찾기 위한 문구 DT 설정 추가
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaInteractionNoticeSettings.generated.h"

class UDataTable;

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Interaction Notice"))
class METROPIA_API UMetropiaInteractionNoticeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Notice",
		meta=(RequiredAssetDataTags="RowStructure=/Script/Metropia.MetropiaInteractionNoticeEffectRow"))
	TSoftObjectPtr<UDataTable> EffectTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(
		TEXT("/Game/Blueprints/UI/Common/Interaction/DT_InteractionNoticeEffects.DT_InteractionNoticeEffects")));

	// 알림 문구 DT. UMetropiaInteractionNoticeSubsystem이 시작 시 로드한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Notice",
		meta=(RequiredAssetDataTags="RowStructure=/Script/Metropia.MetropiaInteractionNoticeTextRow"))
	TSoftObjectPtr<UDataTable> TextTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(
		TEXT("/Game/Blueprints/UI/Common/Interaction/DT_InteractionNoticeTexts.DT_InteractionNoticeTexts")));
};
