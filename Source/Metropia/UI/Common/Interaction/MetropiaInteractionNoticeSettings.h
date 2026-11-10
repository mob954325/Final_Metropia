/*
* [261109] 사용자가 이동한 공통 Interaction 폴더의 알림 WBP 경로 반영
* @date 2026-11-09
*/
/*
* [261109] 화면 알림의 부모 타입과 기본 WBP를 독립 알림 클래스로 변경
* @date 2026-11-09
*/
/*
* [261104] 화면 고정 알림에 기존 그라데이션 안내 박스 클래스 지정
* @date 2026-11-04
*/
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
class UMetropiaInteractionNoticeWidget;

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Interaction Notice"))
class METROPIA_API UMetropiaInteractionNoticeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Notice")
	TSoftClassPtr<UMetropiaInteractionNoticeWidget> ScreenNoticeWidgetClass =
		TSoftClassPtr<UMetropiaInteractionNoticeWidget>(FSoftObjectPath(
			TEXT("/Game/Blueprints/UI/Common/Interaction/WBP_InteractionNotice.WBP_InteractionNotice_C")));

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
