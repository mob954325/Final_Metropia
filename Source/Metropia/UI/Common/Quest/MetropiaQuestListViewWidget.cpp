/*
* [261006] 퀘스트 서브시스템 OnQuestUpdated에 바인딩해 변경 시에만 목록 갱신
* [261013] 테이블의 Description과 ObjectiveText를 각각 설명과 목표로 전달
* [261015] 완료타입·Count·완료 여부를 목록 항목에 전달
* [261015] GameMode로 현재 레벨을 구분하고 DT DisplayLevel로 목록 필터링
* [261015] 현재 레벨 판별을 플로우와 같은 함수 라이브러리로 통합
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
#include "MetropiaQuestListViewWidget.h"

#include "Components/ListView.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"
#include "MetropiaQuestEntryData.h"

void UMetropiaQuestListViewWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		QuestSubsystem = GameInstance->GetSubsystem<UMetropiaQuestSubsystem>();
	}

	if (UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		Subsystem->OnQuestUpdated.AddUniqueDynamic(this, &UMetropiaQuestListViewWidget::RefreshQuestList);
	}

	// 위젯이 생기기 전에 이미 발급된 퀘스트를 표시하기 위한 최초 갱신
	RefreshQuestList();
}

void UMetropiaQuestListViewWidget::NativeDestruct()
{
	if (UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		Subsystem->OnQuestUpdated.RemoveDynamic(this, &UMetropiaQuestListViewWidget::RefreshQuestList);
	}

	Super::NativeDestruct();
}

void UMetropiaQuestListViewWidget::RefreshQuestList()
{
	TArray<UMetropiaQuestEntryData*> Items;

	EMetropiaQuestDisplayLevel CurrentDisplayLevel;
	if (!TryGetCurrentDisplayLevel(CurrentDisplayLevel))
	{
		ListView_Quest->SetListItems(Items);
		return;
	}

	if (const UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		for (const FMetropiaActiveQuest& Quest : Subsystem->GetActiveQuests())
		{
			FMetropiaQuestTableRow Row;
			if (!Subsystem->GetQuestRow(Quest.QuestId, Row) || Row.DisplayLevel != CurrentDisplayLevel)
			{
				continue;
			}

			UMetropiaQuestEntryData* EntryData = NewObject<UMetropiaQuestEntryData>(this);
			EntryData->Title = Row.Title;
			EntryData->Description = Row.Description;
			EntryData->Objective = Row.Objective;
			EntryData->CurrentCount = Quest.CurrentCount;
			EntryData->CompleteType = Row.CompleteType;
			EntryData->Count = Row.Count;
			EntryData->bCompleted = Subsystem->IsQuestCompleted(Quest.QuestId);
			Items.Add(EntryData);
		}
	}

	ListView_Quest->SetListItems(Items);
}

bool UMetropiaQuestListViewWidget::TryGetCurrentDisplayLevel(EMetropiaQuestDisplayLevel& OutLevel) const
{
	return UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(this, OutLevel);
}
