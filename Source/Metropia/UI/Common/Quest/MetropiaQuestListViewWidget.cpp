/*
* [261028] Objective 뒤에 선택적 소지금 표시 및 소지금 변경 시 갱신
* [261006] 퀘스트 서브시스템 OnQuestUpdated에 바인딩해 변경 시에만 목록 갱신
* [261013] 테이블의 Description과 ObjectiveText를 각각 설명과 목표로 전달
* [261015] 완료타입·Count·완료 여부를 목록 항목에 전달
* [261015] GameMode로 현재 레벨을 구분하고 DT DisplayLevel로 목록 필터링
* [261015] 현재 레벨 판별을 플로우와 같은 함수 라이브러리로 통합
* [261016] 퀘스트별 데이터 객체 유지로 엔트리 추가 시 FadeIn, 제거 직전 FadeOut 재생
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
// @date 2026-10-16
// @date 2026-10-28
#include "MetropiaQuestListViewWidget.h"

#include "Components/ListView.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"
#include "MetropiaQuestEntryData.h"
#include "MetropiaQuestEntryWidget.h"

void UMetropiaQuestListViewWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		QuestSubsystem = GameInstance->GetSubsystem<UMetropiaQuestSubsystem>();
		GameProgressSubsystem = GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>();
	}

	if (UMetropiaGameProgressSubsystem* Progress = GameProgressSubsystem.Get())
	{
		Progress->OnMoneyChanged.RemoveAll(this);
		Progress->OnMoneyChanged.AddUObject(this, &UMetropiaQuestListViewWidget::RefreshQuestList);
	}

	if (UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		Subsystem->OnQuestUpdated.AddUniqueDynamic(this, &UMetropiaQuestListViewWidget::RefreshQuestList);
		Subsystem->OnQuestFadeOutStarted.AddUniqueDynamic(this, &UMetropiaQuestListViewWidget::HandleQuestFadeOutStarted);
	}

	// 위젯이 생기기 전에 이미 발급된 퀘스트를 표시하기 위한 최초 갱신
	RefreshQuestList();
}

void UMetropiaQuestListViewWidget::NativeDestruct()
{
	if (UMetropiaGameProgressSubsystem* Progress = GameProgressSubsystem.Get())
	{
		Progress->OnMoneyChanged.RemoveAll(this);
	}
	GameProgressSubsystem.Reset();

	if (UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		Subsystem->OnQuestUpdated.RemoveDynamic(this, &UMetropiaQuestListViewWidget::RefreshQuestList);
		Subsystem->OnQuestFadeOutStarted.RemoveDynamic(this, &UMetropiaQuestListViewWidget::HandleQuestFadeOutStarted);
	}

	Super::NativeDestruct();
}

void UMetropiaQuestListViewWidget::RefreshQuestList()
{
	TArray<UMetropiaQuestEntryData*> Items;
	const UMetropiaGameProgressSubsystem* Progress = GameProgressSubsystem.Get();
	const int32 CurrentMoney = IsValid(Progress) ? Progress->GetMoney() : 0;

	EMetropiaQuestDisplayLevel CurrentDisplayLevel;
	if (!TryGetCurrentDisplayLevel(CurrentDisplayLevel))
	{
		EntryDataByQuestId.Reset();
		ListView_Quest->SetListItems(Items);
		return;
	}

	TSet<FName> VisibleQuestIds;
	if (const UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get())
	{
		for (const FMetropiaActiveQuest& Quest : Subsystem->GetActiveQuests())
		{
			FMetropiaQuestTableRow Row;
			if (!Subsystem->GetQuestRow(Quest.QuestId, Row) || Row.DisplayLevel != CurrentDisplayLevel)
			{
				continue;
			}

			// 퀘스트마다 데이터 객체를 한 번만 만든다. 새 객체만 ListView에 엔트리를 추가시키고 FadeIn을 요청한다.
			TObjectPtr<UMetropiaQuestEntryData>& EntryData = EntryDataByQuestId.FindOrAdd(Quest.QuestId);
			if (!IsValid(EntryData))
			{
				EntryData = NewObject<UMetropiaQuestEntryData>(this);
				EntryData->QuestId = Quest.QuestId;
				EntryData->bPlayFadeIn = true;
			}
			VisibleQuestIds.Add(Quest.QuestId);
			EntryData->Title = Row.Title;
			EntryData->Description = Row.Description;
			EntryData->Objective = Row.Objective;
			if (Row.bMoneyView)
			{
				EntryData->Objective = FText::Format(
					NSLOCTEXT("MetropiaQuest", "QuestObjectiveMoney", "{0} ( {1} / {2} )"),
					Row.Objective, CurrentMoney, Row.TargetMoney);
			}
			EntryData->CurrentCount = Quest.CurrentCount;
			EntryData->CompleteType = Row.CompleteType;
			EntryData->Count = Row.Count;
			EntryData->bCompleted = Subsystem->IsQuestCompleted(Quest.QuestId);
			Items.Add(EntryData);
		}
	}

	// 사라진 퀘스트의 데이터는 버린다. 같은 ID가 다시 발급되면 새 데이터로 엔트리가 추가되어 FadeIn이 재생된다.
	for (auto It = EntryDataByQuestId.CreateIterator(); It; ++It)
	{
		if (!VisibleQuestIds.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	// 이미 있는 엔트리는 데이터 변경 알림으로 표시를 갱신한다.
	for (UMetropiaQuestEntryData* EntryData : Items)
	{
		EntryData->OnChanged.Broadcast();
	}
	ListView_Quest->SetListItems(Items);
}

void UMetropiaQuestListViewWidget::HandleQuestFadeOutStarted(FName QuestId)
{
	UMetropiaQuestEntryWidget* EntryWidget = nullptr;
	if (const TObjectPtr<UMetropiaQuestEntryData>* EntryData = EntryDataByQuestId.Find(QuestId))
	{
		(*EntryData)->bFadingOut = true;
		EntryWidget = ListView_Quest->GetEntryWidgetFromItem<UMetropiaQuestEntryWidget>(*EntryData);
	}

	if (IsValid(EntryWidget))
	{
		EntryWidget->PlayFadeOut();
		return;
	}

	// 이 목록에 없는 퀘스트이거나 엔트리가 아직 만들어지지 않았다면 연출할 대상이 없다.
	UMetropiaQuestFunctionLibrary::NotifyQuestFadeOutFinished(this, QuestId);
}

bool UMetropiaQuestListViewWidget::TryGetCurrentDisplayLevel(EMetropiaQuestDisplayLevel& OutLevel) const
{
	return UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(this, OutLevel);
}
