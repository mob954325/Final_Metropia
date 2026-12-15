/*
* [261118] 목표 문구와 별도로 소지금 표시 여부와 금액 전달
* @date 2026-11-18
* [261109] FadeOut 종료를 목록 위젯에 알리는 OnFadeOutFinished 추가
* @date 2026-11-09
* [261006] 퀘스트 목록 ListView 아이템용 데이터 객체 추가
* [261013] 퀘스트 설명과 목표 표시 문구를 분리하여 전달
* [261015] 완료타입·Count·완료 여부 전달 및 TargetCount 제거
* [261015] 완료타입 기본값을 ITEM_COUNT로 변경
* [261016] 퀘스트 ID와 FadeIn/FadeOut 연출 상태 전달
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
// @date 2026-10-16
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Metropia/Quest/MetropiaQuestTypes.h"
#include "MetropiaQuestEntryData.generated.h"

/**
 * @brief 퀘스트 목록(ListView)의 아이템 한 건이 표시할 내용을 담는 데이터 객체
 * @details MetropiaQuestListViewWidget이 퀘스트 서브시스템의 정보로 만들어 ListView에 넣고,
 *			MetropiaQuestEntryWidget이 이를 읽어 화면에 표시한다.
 *			[261016] 퀘스트마다 한 번 만들어 계속 쓴다. 그래서 ListView는 새 퀘스트에 대해서만 엔트리를 추가하고, 기존 엔트리는 OnChanged로 갱신한다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestEntryData : public UObject
{
	GENERATED_BODY()

public:
	// 퀘스트 ID. 엔트리가 FadeOut 종료를 알릴 때 사용한다.
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FName QuestId;

	// 목록에 새로 추가된 퀘스트면 참. 엔트리 위젯이 목록에 추가될 때 FadeIn을 재생하고 거짓으로 되돌린다.
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	bool bPlayFadeIn = false;

	// 내용이 갱신되면 알린다. 목록 위젯이 같은 데이터 객체를 유지하므로 엔트리는 이 알림으로 표시를 갱신한다.
	DECLARE_MULTICAST_DELEGATE(FOnChanged);
	FOnChanged OnChanged;

	// [261109] 엔트리 위젯의 FadeOut 연출이 끝나면 퀘스트 ID와 함께 알린다. 목록 위젯이 구독해 다음 퀘스트 표시로 넘어간다.
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnFadeOutFinished, FName);
	FOnFadeOutFinished OnFadeOutFinished;

	// 완료되어 FadeOut이 시작된 퀘스트면 참. 엔트리는 FadeOut 연출 중이거나 투명 상태를 유지한다.
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	bool bFadingOut = false;

	// 퀘스트 제목
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FText Title;

	// 퀘스트 설명
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FText Description;

	// 퀘스트 목표 내용
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FText Objective;

	bool bMoneyView = false;
	int32 CurrentMoney = 0;
	int32 TargetMoney = 0;

	// 현재 달성 카운트
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	int32 CurrentCount = 0;

	// 퀘스트 완료타입
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	EMetropiaQuestCompleteType CompleteType = EMetropiaQuestCompleteType::ITEM_COUNT;

	// 목표 달성 카운트
	// [261015] COUNT 조건의 Count를 전달한다.
	// [261015] ITEM_COUNT·KILL_COUNT의 Count를 전달한다.
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	int32 Count = 1;

	// 서브시스템에서 판정한 완료 여부
	UPROPERTY(BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	bool bCompleted = false;
};
