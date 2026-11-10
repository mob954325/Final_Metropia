/*
* [261109] 완료 즉시 제거된 퀘스트를 OnQuestCompleted로 받아 완료 표시 유지·FadeOut 후 다음 퀘스트를 FadeIn하는 연출 큐 추가
* @date 2026-11-09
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
#include "Metropia/Quest/MetropiaQuestSettings.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"
#include "MetropiaQuestEntryData.h"
#include "MetropiaQuestEntryWidget.h"
#include "TimerManager.h"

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
		Subsystem->OnQuestCompleted.AddUniqueDynamic(this, &UMetropiaQuestListViewWidget::HandleQuestCompleted);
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
		Subsystem->OnQuestCompleted.RemoveDynamic(this, &UMetropiaQuestListViewWidget::HandleQuestCompleted);
	}

	// 레벨이 바뀌면 이 목록의 연출은 이어가지 않는다. 퀘스트 진행은 플로우가 이미 끝냈다.
	ClearPresentationQueue();

	Super::NativeDestruct();
}

UMetropiaQuestEntryData* UMetropiaQuestListViewWidget::CreateEntryData(FName QuestId)
{
	UMetropiaQuestEntryData* EntryData = NewObject<UMetropiaQuestEntryData>(this);
	EntryData->QuestId = QuestId;
	EntryData->bPlayFadeIn = true;
	EntryData->OnFadeOutFinished.AddUObject(this, &UMetropiaQuestListViewWidget::HandleEntryFadeOutFinished);
	return EntryData;
}

void UMetropiaQuestListViewWidget::FillEntryData(UMetropiaQuestEntryData* EntryData, const FMetropiaQuestTableRow& Row, int32 CurrentCount, bool bCompleted) const
{
	const UMetropiaGameProgressSubsystem* Progress = GameProgressSubsystem.Get();
	const int32 CurrentMoney = IsValid(Progress) ? Progress->GetMoney() : 0;

	EntryData->Title = Row.Title;
	EntryData->Description = Row.Description;
	EntryData->Objective = Row.Objective;
	if (Row.bMoneyView)
	{
		EntryData->Objective = FText::Format(
			NSLOCTEXT("MetropiaQuest", "QuestObjectiveMoney", "{0} ( {1} / {2} )"),
			Row.Objective, CurrentMoney, Row.TargetMoney);
	}
	EntryData->CurrentCount = CurrentCount;
	EntryData->CompleteType = Row.CompleteType;
	EntryData->Count = Row.Count;
	EntryData->bCompleted = bCompleted;
}

void UMetropiaQuestListViewWidget::RefreshQuestList()
{
	TArray<UMetropiaQuestEntryData*> Items;

	EMetropiaQuestDisplayLevel CurrentDisplayLevel;
	if (!TryGetCurrentDisplayLevel(CurrentDisplayLevel))
	{
		ClearPresentationQueue();
		ListView_Quest->SetListItems(Items);
		return;
	}

	TSet<FName> VisibleQuestIds;

	// 완료되어 연출 중인 퀘스트는 맨 앞 한 건만 보여준다. 뒤의 것은 차례를 기다린다.
	for (int32 HeldIndex = 0; HeldIndex < HeldQuestIds.Num(); ++HeldIndex)
	{
		VisibleQuestIds.Add(HeldQuestIds[HeldIndex]);
		if (HeldIndex == 0)
		{
			if (const TObjectPtr<UMetropiaQuestEntryData>* HeldData = EntryDataByQuestId.Find(HeldQuestIds[0]); HeldData && IsValid(*HeldData))
			{
				Items.Add(*HeldData);
			}
		}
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

			// 같은 ID가 완료 연출이 끝나기 전에 다시 발급된 경우에도 연출이 끝난 뒤에 표시한다.
			if (HeldQuestIds.Contains(Quest.QuestId))
			{
				continue;
			}

			// 완료 연출 중에는 새 퀘스트를 아직 보여주지 않는다. 연출이 끝나면 목록을 다시 그려 FadeIn과 함께 나타난다.
			const TObjectPtr<UMetropiaQuestEntryData>* ExistingData = EntryDataByQuestId.Find(Quest.QuestId);
			if (!HeldQuestIds.IsEmpty() && (ExistingData == nullptr || !IsValid(*ExistingData)))
			{
				continue;
			}

			// 퀘스트마다 데이터 객체를 한 번만 만든다. 새 객체만 ListView에 엔트리를 추가시키고 FadeIn을 요청한다.
			TObjectPtr<UMetropiaQuestEntryData>& EntryData = EntryDataByQuestId.FindOrAdd(Quest.QuestId);
			if (!IsValid(EntryData))
			{
				EntryData = CreateEntryData(Quest.QuestId);
			}
			VisibleQuestIds.Add(Quest.QuestId);
			FillEntryData(EntryData, Row, Quest.CurrentCount, Subsystem->IsQuestCompleted(Quest.QuestId));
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

void UMetropiaQuestListViewWidget::HandleQuestCompleted(FName QuestId)
{
	const UMetropiaQuestSubsystem* Subsystem = QuestSubsystem.Get();
	EMetropiaQuestDisplayLevel CurrentDisplayLevel;
	FMetropiaQuestTableRow Row;
	if (!IsValid(Subsystem) || !TryGetCurrentDisplayLevel(CurrentDisplayLevel) || !Subsystem->GetQuestRow(QuestId, Row) ||
		Row.DisplayLevel != CurrentDisplayLevel || HeldQuestIds.Contains(QuestId))
	{
		// 이 목록에 표시하지 않는 퀘스트라 연출할 것이 없다.
		return;
	}

	// 이미 완료 연출 중인 퀘스트가 있으면 뒤에서 차례를 기다린다. 아직 표시하지 않은 퀘스트도 완료 상태로 한 번은 보여준다.
	TObjectPtr<UMetropiaQuestEntryData>& EntryData = EntryDataByQuestId.FindOrAdd(QuestId);
	if (!IsValid(EntryData))
	{
		EntryData = CreateEntryData(QuestId);
	}
	FillEntryData(EntryData, Row, FMath::Max(1, Row.Count), true);
	HeldQuestIds.Add(QuestId);

	// 맨 앞이면 이 호출로 완료 표시(체크·취소선·하이라이트)가 재생된다.
	RefreshQuestList();
	if (HeldQuestIds.Num() == 1)
	{
		BeginHeadPresentation();
	}
}

void UMetropiaQuestListViewWidget::BeginHeadPresentation()
{
	if (HeldQuestIds.IsEmpty())
	{
		return;
	}

	const float HoldTime = GetDefault<UMetropiaQuestSettings>()->CompletedEntryHoldTime;
	UWorld* World = GetWorld();
	if (HoldTime <= 0.0f || !IsValid(World))
	{
		HandleHoldExpired();
		return;
	}
	World->GetTimerManager().SetTimer(PresentationTimer, this, &UMetropiaQuestListViewWidget::HandleHoldExpired, HoldTime, false);
}

void UMetropiaQuestListViewWidget::HandleHoldExpired()
{
	if (HeldQuestIds.IsEmpty())
	{
		return;
	}

	// 완료 표시를 충분히 보여줬으니 FadeOut을 재생한다. 연출할 엔트리가 없거나 대기하지 않는 설정이면 바로 넘어간다.
	const FName QuestId = HeldQuestIds[0];
	const float FadeOutTimeout = GetDefault<UMetropiaQuestSettings>()->FadeOutTimeout;
	UMetropiaQuestEntryData* EntryData = EntryDataByQuestId.FindRef(QuestId);
	UMetropiaQuestEntryWidget* EntryWidget = IsValid(EntryData) ? ListView_Quest->GetEntryWidgetFromItem<UMetropiaQuestEntryWidget>(EntryData) : nullptr;
	UWorld* World = GetWorld();
	if (FadeOutTimeout <= 0.0f || !IsValid(EntryWidget) || !IsValid(World))
	{
		FinishHeadPresentation();
		return;
	}

	EntryData->bFadingOut = true;
	// 연출 종료 알림이 오지 않아도 제한 시간 뒤에는 다음으로 넘어간다.
	World->GetTimerManager().SetTimer(PresentationTimer, this, &UMetropiaQuestListViewWidget::FinishHeadPresentation, FadeOutTimeout, false);
	EntryWidget->PlayFadeOut();
}

void UMetropiaQuestListViewWidget::HandleEntryFadeOutFinished(FName QuestId)
{
	if (HeldQuestIds.IsEmpty() || HeldQuestIds[0] != QuestId)
	{
		return;
	}
	const UMetropiaQuestEntryData* EntryData = EntryDataByQuestId.FindRef(QuestId);
	if (IsValid(EntryData) && EntryData->bFadingOut)
	{
		FinishHeadPresentation();
	}
}

void UMetropiaQuestListViewWidget::FinishHeadPresentation()
{
	if (HeldQuestIds.IsEmpty())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PresentationTimer);
	}
	const FName QuestId = HeldQuestIds[0];
	HeldQuestIds.RemoveAt(0);
	// 같은 ID가 이미 다시 발급됐을 수 있으므로 완료 연출에 쓴 데이터는 확실히 버려 새 데이터로 FadeIn시킨다.
	EntryDataByQuestId.Remove(QuestId);

	// 다음 완료 연출이 있으면 그것을, 없으면 대기하던 새 퀘스트를 보여준다.
	RefreshQuestList();
	BeginHeadPresentation();
}

void UMetropiaQuestListViewWidget::ClearPresentationQueue()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PresentationTimer);
	}
	HeldQuestIds.Reset();
	EntryDataByQuestId.Reset();
}

bool UMetropiaQuestListViewWidget::TryGetCurrentDisplayLevel(EMetropiaQuestDisplayLevel& OutLevel) const
{
	return UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(this, OutLevel);
}
