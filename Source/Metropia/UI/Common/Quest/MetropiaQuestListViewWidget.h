/*
* [261109] 완료 즉시 제거된 퀘스트의 완료 표시 유지·FadeOut·다음 퀘스트 FadeIn 연출 큐 추가
* @date 2026-11-09
* [261028] 공통 소지금 변경 알림 구독으로 퀘스트 목표 문구 갱신
* [261006] 퀘스트 목록 위젯 베이스 클래스 추가 (ListView_Quest 바인딩)
* [261006] 퀘스트 서브시스템 OnQuestUpdated에 바인딩해 변경 시에만 목록 갱신
* [261015] 현재 레벨 종류와 DT DisplayLevel이 일치하는 퀘스트만 표시
* [261016] 퀘스트별 데이터 객체 유지로 엔트리 추가 시 FadeIn, 제거 직전 FadeOut 재생
*/
// @date 2026-10-06
// @date 2026-10-15
// @date 2026-10-16
// @date 2026-10-28
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "Metropia/Quest/MetropiaQuestTypes.h"
#include "MetropiaQuestListViewWidget.generated.h"

class UListView;
class UMetropiaGameProgressSubsystem;
class UMetropiaQuestEntryData;
class UMetropiaQuestSubsystem;

/**
 * @brief 퀘스트 엔트리를 세로로 나열하는 ListView를 가진 위젯의 베이스 클래스
 * @details WBP_QuestListViewWidget의 부모 클래스로 지정한다. ListView의 이름은 ListView_Quest여야 한다.
 *			생성될 때 한 번 목록을 그리고, 이후에는 퀘스트 서브시스템의 OnQuestUpdated가 올 때만 다시 그린다.
 *			(Tick을 쓰지 않는다)
 *			[261028] 소지금 변경 알림에도 목표 금액 표시를 갱신한다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestListViewWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 퀘스트 엔트리를 담는 세로 ListView
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UListView> ListView_Quest;

private:
	// 서브시스템의 진행 중 퀘스트로 ListView 아이템을 다시 만든다.
	UFUNCTION()
	void RefreshQuestList();

	// 현재 GameMode 종류로 Dungeon/Cooking을 구분한다. 다른 레벨이면 거짓.
	bool TryGetCurrentDisplayLevel(EMetropiaQuestDisplayLevel& OutLevel) const;

	// 플로우가 완료한 퀘스트를 제거하기 직전에 호출된다. 활성 목록에서 곧 사라지므로 이 목록에서 완료 표시를 유지하고,
	// 유지 시간이 지나면 FadeOut한 뒤 다음 퀘스트를 FadeIn으로 보여준다. 이 목록에 표시하지 않는 퀘스트면 무시한다.
	UFUNCTION()
	void HandleQuestCompleted(FName QuestId);

	// 맨 앞 완료 연출의 유지 시간을 시작한다. 다 끝났으면 아무것도 하지 않는다.
	void BeginHeadPresentation();

	// 유지 시간이 끝나면 FadeOut을 재생한다. 연출할 엔트리가 없으면 바로 다음으로 넘어간다.
	void HandleHoldExpired();

	// 엔트리 데이터의 FadeOut 종료 알림. 맨 앞 연출이면 다음으로 넘어간다.
	void HandleEntryFadeOutFinished(FName QuestId);

	// 맨 앞 완료 연출을 끝내고 다음 완료 연출 또는 대기 중이던 새 퀘스트를 보여준다.
	void FinishHeadPresentation();

	// 연출 큐와 타이머, 표시 데이터를 모두 비운다.
	void ClearPresentationQueue();

	UMetropiaQuestEntryData* CreateEntryData(FName QuestId);
	void FillEntryData(UMetropiaQuestEntryData* EntryData, const FMetropiaQuestTableRow& Row, int32 CurrentCount, bool bCompleted) const;

	TWeakObjectPtr<UMetropiaQuestSubsystem> QuestSubsystem;
	TWeakObjectPtr<UMetropiaGameProgressSubsystem> GameProgressSubsystem;

	// 현재 목록의 아이템. 퀘스트마다 한 번 만들어 유지하므로 새 퀘스트만 엔트리가 추가되어 FadeIn이 재생되고,
	// 완료 연출 때 퀘스트 ID로 엔트리 위젯을 찾는 데도 쓴다.
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UMetropiaQuestEntryData>> EntryDataByQuestId;

	// 완료되어 연출을 기다리는 퀘스트 ID. 맨 앞 한 건만 목록에 보이고, 나머지와 새 퀘스트는 차례를 기다린다.
	TArray<FName> HeldQuestIds;

	// 맨 앞 연출의 완료 표시 유지·FadeOut 대기 타이머
	FTimerHandle PresentationTimer;
};
