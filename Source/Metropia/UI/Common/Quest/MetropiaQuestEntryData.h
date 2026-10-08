/*
* [261006] 퀘스트 목록 ListView 아이템용 데이터 객체 추가
*/
// @date 2026-10-06
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MetropiaQuestEntryData.generated.h"

/**
 * @brief 퀘스트 목록(ListView)의 아이템 한 건이 표시할 내용을 담는 데이터 객체
 * @details MetropiaQuestListViewWidget이 퀘스트 서브시스템의 정보로 만들어 ListView에 넣고,
 *			MetropiaQuestEntryWidget이 이를 읽어 화면에 표시한다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestEntryData : public UObject
{
	GENERATED_BODY()

public:
	// 퀘스트 제목
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FText Title;

	// 퀘스트 목표 내용
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FText Objective;

	// 현재 달성 카운트
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	int32 CurrentCount = 0;

	// 목표 달성 카운트
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	int32 TargetCount = 0;
};
