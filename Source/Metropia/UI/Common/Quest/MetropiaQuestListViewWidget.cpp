/*
* [261006] 퀘스트 서브시스템 OnQuestUpdated에 바인딩해 변경 시에만 목록 갱신
*/
// @date 2026-10-06
#include "MetropiaQuestListViewWidget.h"

#include "Components/ListView.h"
#include "Engine/GameInstance.h"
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

	if (const UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		for (const FMetropiaActiveQuest& Quest : Subsystem->GetActiveQuests())
		{
			FMetropiaQuestTableRow Row;
			if (!Subsystem->GetQuestRow(Quest.QuestId, Row))
			{
				continue;
			}

			UMetropiaQuestEntryData* EntryData = NewObject<UMetropiaQuestEntryData>(this);
			EntryData->Title = Row.Title;
			EntryData->Objective = Row.Description;
			EntryData->CurrentCount = Quest.CurrentCount;
			EntryData->TargetCount = Row.TargetCount;
			Items.Add(EntryData);
		}
	}

	ListView_Quest->SetListItems(Items);
}
