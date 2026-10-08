/*
* [261001] 퀘스트 DataTable 행 구조체와 진행 중 퀘스트 구조체 추가
* [261006] 퀘스트 DataTable 행에 퀘스트 제목(Title) 추가
*/
// @date 2026-10-01
// @date 2026-10-06
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MetropiaQuestTypes.generated.h"

/**
 * @brief 퀘스트 정의 DataTable의 행
 * @details 행 이름(Row Name)이 곧 퀘스트 ID다.
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaQuestTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 퀘스트 제목
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Title;

	// 퀘스트 내용
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Description;

	// 퀘스트 완료에 필요한 달성 카운트
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
	int32 TargetCount = 1;
};

/**
 * @brief 현재 진행 중인 퀘스트 한 건의 ID와 달성 카운트
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaActiveQuest
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FName QuestId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 CurrentCount = 0;
};
