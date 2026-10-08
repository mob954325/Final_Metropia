/*
* [261001] 퀘스트 발급·달성 카운트 관리 서브시스템 추가
* [261006] 퀘스트 목록·카운트 변경 알림 델리게이트(OnQuestUpdated) 추가
* [261006] 퀘스트 발급 실패 시 PrintStringWithClass로 사유 출력
*/
// @date 2026-10-01
// @date 2026-10-06
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaQuestTypes.h"
#include "MetropiaQuestSubsystem.generated.h"

class UDataTable;
class UMetropiaQuestProgressDataAsset;

// 퀘스트 발급, 제거, 달성 카운트가 실제로 바뀐 직후에 호출된다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetropiaQuestUpdated);

/**
 * @brief 퀘스트 발급과 달성 카운트를 관리하는 게임 인스턴스 서브시스템
 * @details 퀘스트 정의(ID, 내용, 목표 카운트)는 DataTable에서 읽고,
 *			진행 중인 퀘스트와 달성 카운트는 ProgressDataAsset에 기록한다.
 *			두 에셋은 ProjectSettings의 MetropiaQuestSettings에서 지정한다.
 *			목표 카운트에 도달한 퀘스트도 RemoveQuest를 호출하기 전까지 진행 목록에 남는다.
 *			블루프린트에서는 MetropiaQuestFunctionLibrary의 정적 함수로 호출한다.
 *			UI 등은 OnQuestUpdated에 바인딩해 변경이 있을 때만 갱신한다. (Tick으로 폴링하지 않는다)
 */
UCLASS()
class METROPIA_API UMetropiaQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 진행 중인 퀘스트 목록이나 달성 카운트가 바뀌면 브로드캐스트한다.
	UPROPERTY(BlueprintAssignable, Category="Metropia|Quest")
	FOnMetropiaQuestUpdated OnQuestUpdated;

	// DT에 있는 퀘스트를 진행 목록에 추가한다. DT에 없거나 이미 진행 중이면 거짓.
	// 실패하면 사유(세팅 미지정, 이미 진행 중, DT에 없음)를 PrintStringWithClass로 화면과 로그에 출력한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool IssueQuest(FName QuestId);

	// 달성 카운트를 Amount만큼 더한다. 결과는 0 ~ TargetCount로 제한되며 음수도 허용한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool AddQuestProgress(FName QuestId, int32 Amount = 1);

	// 달성 카운트를 직접 지정한다. 결과는 0 ~ TargetCount로 제한된다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool SetQuestProgress(FName QuestId, int32 NewCount);

	// 진행 목록에서 퀘스트를 제거한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest")
	bool RemoveQuest(FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool IsQuestActive(FName QuestId) const;

	// 진행 중이며 달성 카운트가 목표 카운트에 도달했으면 참
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool IsQuestCompleted(FName QuestId) const;

	// 진행 중인 퀘스트의 현재/목표 카운트를 반환한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool GetQuestProgress(FName QuestId, int32& OutCurrentCount, int32& OutTargetCount) const;

	// DT에서 퀘스트 정의(내용, 목표 카운트)를 가져온다. 없으면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	bool GetQuestRow(FName QuestId, FMetropiaQuestTableRow& OutRow) const;

	UFUNCTION(BlueprintPure, Category="Metropia|Quest")
	TArray<FMetropiaActiveQuest> GetActiveQuests() const;

private:
	const FMetropiaQuestTableRow* FindQuestRow(FName QuestId) const;
	FMetropiaActiveQuest* FindActiveQuest(FName QuestId);
	const FMetropiaActiveQuest* FindActiveQuest(FName QuestId) const;

	// 달성 카운트를 0 ~ TargetCount로 제한해 기록한다.
	bool ApplyQuestCount(FName QuestId, int32 NewCount);

	// Settings에서 지정한 퀘스트 정의 테이블
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> QuestTable;

	// Settings에서 지정한 진행 상태 DataAsset
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaQuestProgressDataAsset> ProgressDataAsset;
};
