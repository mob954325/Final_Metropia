/*
* [261001] 퀘스트 DataTable과 진행 DataAsset을 지정하는 프로젝트 세팅 추가
*/
// @date 2026-10-01
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaQuestSettings.generated.h"

class UDataTable;
class UMetropiaQuestProgressDataAsset;

/**
 * @brief 퀘스트 세팅 클래스
 * @details 프로젝트 세팅에서 퀘스트 정의 DataTable과 진행 상태 DataAsset을 지정한다.
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaQuestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 퀘스트 정의 테이블. 행 구조체는 FMetropiaQuestTableRow, 행 이름이 퀘스트 ID다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest")
	TSoftObjectPtr<UDataTable> QuestTable;

	// 현재 진행 중인 퀘스트와 달성 카운트를 기록할 DataAsset
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest")
	TSoftObjectPtr<UMetropiaQuestProgressDataAsset> ProgressDataAsset;
};
