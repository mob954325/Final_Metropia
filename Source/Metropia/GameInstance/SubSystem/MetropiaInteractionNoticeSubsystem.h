/*
* [261006] 상호작용 알림 문구 DT를 로드해 보관하는 서브시스템 추가
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaInteractionNoticeSubsystem.generated.h"

class UDataTable;

/**
 * @brief 상호작용 알림 문구 DT를 시작 시 로드해 보관하는 모델 서브시스템
 * @details DT 에셋은 ProjectSettings의 MetropiaInteractionNoticeSettings::TextTable에서 지정한다.
 *			호출부는 이 서브시스템을 직접 얻지 않고 MetropiaInteractionNoticeFunctionLibrary의
 *			정적 함수 GetInteractionNoticeText로 RowName만 넘겨 조회한다.
 */
UCLASS()
class METROPIA_API UMetropiaInteractionNoticeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// RowName에 해당하는 문구를 가져온다. DT나 행이 없으면 거짓.
	bool FindNoticeText(FName TextRowName, FText& OutText) const;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> TextTable;
};
