/*
* [261109] 완료 즉시 제거·다음 퀘스트 발급(AdvanceAfterCompletion)으로 변경하고 3초 유지·FadeOut 대기·완료 잠금 제거
* [261109] LevelEntryQuestIds 기반 레벨 진입 재발급 제거
* [261109] OtherCategoryRestarts 검증 및 완료 시 다른 카테고리 시작점 강제 변경 적용
* @date 2026-11-09
* [261106] AdditionalGoalApplied 이벤트는 MoneyBranches 대상만 완료하도록 이벤트 목록 선택 보강
* [261106] 금액 분기 원본의 일반 이벤트 목록 중복은 경고 후 무시하여 전체 플로우 중단 방지
* [261106] 이벤트 수신·완료 검사·금액 분기·다음 단계 발급 진단 로그 추가
* @date 2026-11-06
* [261105] 플로우 에셋에 정의한 완료 이벤트를 처리하고 이벤트 대상 검증 추가
* @date 2026-11-05
* [261103] 카테고리별 진행 상태를 처음으로 되돌리는 ResetFlow 추가
* [261015] 카테고리별 자동 발급·완료 3초 유지·보유 금액에 따른 양쪽 카테고리 반복 구현
* [261015] LevelEntryQuestIds에 지정한 레벨 진입 시 퀘스트 무조건 재발급
* [261016] 완료 퀘스트 제거 전 UI FadeOut 종료까지 대기(제한 시간 후 강제 제거)
*/
// @date 2026-10-15
// @date 2026-11-03
#include "MetropiaQuestFlowSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "MetropiaQuestFlowDataAsset.h"
#include "MetropiaQuestSettings.h"
#include "MetropiaQuestSubsystem.h"
#include "MetropiaQuestLog.h"

void UMetropiaQuestFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	QuestSubsystem = Collection.InitializeDependency<UMetropiaQuestSubsystem>();
	GameProgressSubsystem = Collection.InitializeDependency<UMetropiaGameProgressSubsystem>();
	FlowData = GetDefault<UMetropiaQuestSettings>()->FlowDataAsset.LoadSynchronous();
	bFlowValid = ValidateFlow();
	UE_LOG(LogMetropiaQuest, Log, TEXT("[FlowInit] result=%s asset=%s world=%s"),
		bFlowValid ? TEXT("SUCCESS") : TEXT("FAIL"), *GetPathNameSafe(FlowData), *GetNameSafe(GetWorld()));
	if (IsValid(FlowData))
	{
		for (const FMetropiaQuestMoneyBranch& Branch : FlowData->MoneyBranches)
		{
			UE_LOG(LogMetropiaQuest, Log, TEXT("[BranchConfig] quest=%s event=%s requiredMoney=%d below=%s atLeast=%s repeatOther=%s"),
				*Branch.AfterQuestId.ToString(), *UEnum::GetValueAsString(Branch.CompletionEvent), Branch.RequiredMoney,
				*Branch.BelowMoneyQuestId.ToString(), *Branch.AtLeastMoneyQuestId.ToString(), *Branch.RepeatOtherCategoryFromQuestId.ToString());
		}
		for (const FMetropiaQuestOtherRestart& Restart : FlowData->OtherCategoryRestarts)
		{
			UE_LOG(LogMetropiaQuest, Log, TEXT("[RestartConfig] quest=%s restartOther=%s"), *Restart.AfterQuestId.ToString(), *Restart.RestartQuestId.ToString());
		}
	}
	if (!bFlowValid)
	{
		return;
	}

	QuestSubsystem->OnQuestUpdated.AddUniqueDynamic(this, &UMetropiaQuestFlowSubsystem::HandleQuestUpdated);
	WorldInitializedHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UMetropiaQuestFlowSubsystem::HandleWorldInitializedActors);
	if (UWorld* World = GetWorld(); IsValid(World) && World->IsGameWorld() && World->HasBegunPlay())
	{
		HandleWorldBeginPlay(World);
	}
}

void UMetropiaQuestFlowSubsystem::Deinitialize()
{
	bFlowValid = false;
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitializedHandle);
	UnbindWorldBeginPlay();
	if (IsValid(QuestSubsystem))
	{
		QuestSubsystem->OnQuestUpdated.RemoveDynamic(this, &UMetropiaQuestFlowSubsystem::HandleQuestUpdated);
	}
	Super::Deinitialize();
}

FName UMetropiaQuestFlowSubsystem::GetCurrentQuestId(EMetropiaQuestDisplayLevel DisplayLevel) const
{
	return GetState(DisplayLevel).CurrentQuestId;
}

bool UMetropiaQuestFlowSubsystem::IsFlowFinished(EMetropiaQuestDisplayLevel DisplayLevel) const
{
	return bFlowValid && GetState(DisplayLevel).bFinished;
}

void UMetropiaQuestFlowSubsystem::ResetFlow()
{
	CookingState = FMetropiaQuestCategoryFlowState();
	DungeonState = FMetropiaQuestCategoryFlowState();
}

void UMetropiaQuestFlowSubsystem::NotifyFlowEvent(EMetropiaQuestFlowEvent Event)
{
	UE_LOG(LogMetropiaQuest, Log, TEXT("[FlowEvent] event=%s result=RECEIVED valid=%d updating=%d money=%d world=%s"),
		*UEnum::GetValueAsString(Event), bFlowValid, bUpdatingFlow, IsValid(GameProgressSubsystem) ? GameProgressSubsystem->GetMoney() : -1, *GetNameSafe(GetWorld()));
	if (!bFlowValid || bUpdatingFlow || Event == EMetropiaQuestFlowEvent::None)
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[FlowEvent] event=%s result=SKIP reason=%s"), *UEnum::GetValueAsString(Event),
			!bFlowValid ? TEXT("InvalidFlow") : (bUpdatingFlow ? TEXT("ReentrantUpdate") : TEXT("EmptyEvent")));
		return;
	}
	// 동기 콜백에서 다음 퀘스트를 발급해도 같은 이벤트를 다시 적용하지 않는다.
	const TArray<FMetropiaActiveQuest> ActiveQuests = QuestSubsystem->GetActiveQuests();
	for (const FMetropiaQuestMoneyBranch& Branch : FlowData->MoneyBranches)
	{
		if (Branch.CompletionEvent == Event && !ActiveQuests.ContainsByPredicate(
			[&Branch](const FMetropiaActiveQuest& Quest) { return Quest.QuestId == Branch.AfterQuestId; }))
		{
			UE_LOG(LogMetropiaQuest, Log, TEXT("[BranchEligibility] quest=%s event=%s result=SKIP reason=SourceQuestInactive money=%d requiredMoney=%d activeCount=%d"),
				*Branch.AfterQuestId.ToString(), *UEnum::GetValueAsString(Event), GameProgressSubsystem->GetMoney(), Branch.RequiredMoney, ActiveQuests.Num());
		}
	}
	// AdditionalGoalApplied는 일반 완료 목록이 없고 MoneyBranches로만 지정한다.
	const TArray<FName>& EventQuestIds = Event == EMetropiaQuestFlowEvent::BusinessFinished ? FlowData->BusinessFinishedQuestIds
		: (Event == EMetropiaQuestFlowEvent::EscapeFinished ? FlowData->EscapeFinishedQuestIds : EmptyQuestIds);
	{
		TGuardValue<bool> Guard(bUpdatingFlow, true);
		for (const FMetropiaActiveQuest& Quest : ActiveQuests)
		{
			const FMetropiaQuestMoneyBranch* Branch = FlowData->MoneyBranches.FindByPredicate(
				[&Quest](const FMetropiaQuestMoneyBranch& Candidate) { return Candidate.AfterQuestId == Quest.QuestId; });
			const bool bMatchesEvent = Branch != nullptr
				? Branch->CompletionEvent == Event : EventQuestIds.Contains(Quest.QuestId);
			UE_LOG(LogMetropiaQuest, Log, TEXT("[EventCheck] quest=%s event=%s result=%s branch=%d expectedEvent=%s progress=%d reason=%s"),
				*Quest.QuestId.ToString(), *UEnum::GetValueAsString(Event), bMatchesEvent ? TEXT("MATCH") : TEXT("SKIP"),
				Branch != nullptr, Branch ? *UEnum::GetValueAsString(Branch->CompletionEvent) : TEXT("EventQuestList"),
				Quest.CurrentCount, bMatchesEvent ? TEXT("Eligible") : TEXT("EventMismatchOrNotRegistered"));
			if (bMatchesEvent)
			{
				const bool bAccepted = QuestSubsystem->SetQuestFinished(Quest.QuestId, true);
				UE_LOG(LogMetropiaQuest, Log, TEXT("[EventComplete] quest=%s event=%s result=%s"),
					*Quest.QuestId.ToString(), *UEnum::GetValueAsString(Event), bAccepted ? TEXT("SUCCESS") : TEXT("FAIL"));
			}
		}
	}
	HandleQuestUpdated();
}

const TArray<FName>& UMetropiaQuestFlowSubsystem::GetQuestIds(EMetropiaQuestDisplayLevel DisplayLevel) const
{
	if (!IsValid(FlowData))
	{
		return EmptyQuestIds;
	}
	return DisplayLevel == EMetropiaQuestDisplayLevel::Cooking ? FlowData->CookingQuestIds : FlowData->DungeonQuestIds;
}

FMetropiaQuestCategoryFlowState& UMetropiaQuestFlowSubsystem::GetState(EMetropiaQuestDisplayLevel DisplayLevel)
{
	return DisplayLevel == EMetropiaQuestDisplayLevel::Cooking ? CookingState : DungeonState;
}

const FMetropiaQuestCategoryFlowState& UMetropiaQuestFlowSubsystem::GetState(EMetropiaQuestDisplayLevel DisplayLevel) const
{
	return DisplayLevel == EMetropiaQuestDisplayLevel::Cooking ? CookingState : DungeonState;
}

bool UMetropiaQuestFlowSubsystem::ValidateFlow() const
{
	if (!IsValid(QuestSubsystem) || !IsValid(GameProgressSubsystem) || !IsValid(FlowData))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("Quest Flow: FlowDataAsset or required subsystem is unavailable. Automatic flow is disabled."));
		return false;
	}

	TSet<FName> SeenIds;
	for (EMetropiaQuestDisplayLevel Level : {EMetropiaQuestDisplayLevel::Cooking, EMetropiaQuestDisplayLevel::Dungeon})
	{
		for (FName QuestId : GetQuestIds(Level))
		{
			FMetropiaQuestTableRow Row;
			if (QuestId.IsNone() || SeenIds.Contains(QuestId) || !QuestSubsystem->GetQuestRow(QuestId, Row) || Row.DisplayLevel != Level)
			{
				UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: invalid, duplicate, missing, or wrong-category quest '%s'."), *QuestId.ToString());
				return false;
			}
			SeenIds.Add(QuestId);
		}
	}

	TSet<FName> BranchSources;
	for (const FMetropiaQuestMoneyBranch& Branch : FlowData->MoneyBranches)
	{
		FMetropiaQuestTableRow SourceRow;
		if (!SeenIds.Contains(Branch.AfterQuestId) || BranchSources.Contains(Branch.AfterQuestId) || Branch.RequiredMoney < 1 ||
			!QuestSubsystem->GetQuestRow(Branch.AfterQuestId, SourceRow))
		{
			UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: invalid money branch for '%s'."), *Branch.AfterQuestId.ToString());
			return false;
		}
		const TArray<FName>& Ids = GetQuestIds(SourceRow.DisplayLevel);
		if (Branch.CompletionEvent != EMetropiaQuestFlowEvent::None && SourceRow.CompleteType != EMetropiaQuestCompleteType::MANUAL)
		{
			UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: event-driven money branch '%s' must use MANUAL completion."), *Branch.AfterQuestId.ToString());
			return false;
		}
		if (Branch.BelowMoneyQuestId.IsNone() || !Ids.Contains(Branch.BelowMoneyQuestId) ||
			(!Branch.AtLeastMoneyQuestId.IsNone() && !Ids.Contains(Branch.AtLeastMoneyQuestId)))
		{
			UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: money branch destinations must belong to the source category: '%s'."), *Branch.AfterQuestId.ToString());
			return false;
		}
		if (!Branch.RepeatOtherCategoryFromQuestId.IsNone())
		{
			FMetropiaQuestTableRow OtherRow;
			if (!SeenIds.Contains(Branch.RepeatOtherCategoryFromQuestId) ||
				!QuestSubsystem->GetQuestRow(Branch.RepeatOtherCategoryFromQuestId, OtherRow) || OtherRow.DisplayLevel == SourceRow.DisplayLevel)
			{
				UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: repeated quest must belong to the other category: '%s'."), *Branch.RepeatOtherCategoryFromQuestId.ToString());
				return false;
			}
		}
		BranchSources.Add(Branch.AfterQuestId);
	}

	TSet<FName> RestartSources;
	for (const FMetropiaQuestOtherRestart& Restart : FlowData->OtherCategoryRestarts)
	{
		FMetropiaQuestTableRow SourceRow;
		FMetropiaQuestTableRow RestartRow;
		if (!SeenIds.Contains(Restart.AfterQuestId) || RestartSources.Contains(Restart.AfterQuestId) || !SeenIds.Contains(Restart.RestartQuestId) ||
			!QuestSubsystem->GetQuestRow(Restart.AfterQuestId, SourceRow) || !QuestSubsystem->GetQuestRow(Restart.RestartQuestId, RestartRow) ||
			SourceRow.DisplayLevel == RestartRow.DisplayLevel)
		{
			UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: invalid other-category restart '%s' -> '%s'."), *Restart.AfterQuestId.ToString(), *Restart.RestartQuestId.ToString());
			return false;
		}
		RestartSources.Add(Restart.AfterQuestId);
	}

	TSet<FName> EventSources;
	for (const TArray<FName>* EventIds : {&FlowData->BusinessFinishedQuestIds, &FlowData->EscapeFinishedQuestIds})
	{
		for (FName QuestId : *EventIds)
		{
			// 이벤트 실행도 MoneyBranches를 우선한다. 중복 목록은 사용하지 않으므로 전체 플로우를 중단하지 않는다.
			if (BranchSources.Contains(QuestId))
			{
				UE_LOG(LogMetropiaQuest, Warning, TEXT("[EventConfig] quest=%s result=SKIP reason=RedundantMoneyBranchEntry action=UseBranchCompletionEvent"), *QuestId.ToString());
				continue;
			}
			FMetropiaQuestTableRow Row;
			if (!SeenIds.Contains(QuestId) || EventSources.Contains(QuestId) ||
				!QuestSubsystem->GetQuestRow(QuestId, Row) || Row.CompleteType != EMetropiaQuestCompleteType::MANUAL)
			{
				UE_LOG(LogMetropiaQuest, Error, TEXT("Quest Flow: invalid or duplicate completion event quest '%s'."), *QuestId.ToString());
				return false;
			}
			EventSources.Add(QuestId);
		}
	}

	return true;
}

void UMetropiaQuestFlowSubsystem::HandleWorldInitializedActors(const FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	if (!IsValid(World) || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	UnbindWorldBeginPlay();
	BoundWorld = World;
	WorldBeginPlayHandle = World->OnWorldBeginPlay.AddUObject(this, &UMetropiaQuestFlowSubsystem::HandleWorldBeginPlay, World);
}

void UMetropiaQuestFlowSubsystem::UnbindWorldBeginPlay()
{
	if (UWorld* World = BoundWorld.Get())
	{
		World->OnWorldBeginPlay.Remove(WorldBeginPlayHandle);
	}
	BoundWorld.Reset();
	WorldBeginPlayHandle.Reset();
}

void UMetropiaQuestFlowSubsystem::HandleWorldBeginPlay(UWorld* World)
{
	if (!bFlowValid || !IsValid(World) || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	EMetropiaQuestDisplayLevel Level;
	if (UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(World, Level))
	{
		TryStartCategory(Level);
	}
}

void UMetropiaQuestFlowSubsystem::TryStartCategory(EMetropiaQuestDisplayLevel DisplayLevel)
{
	if (bUpdatingFlow)
	{
		return;
	}
	{
		TGuardValue<bool> Guard(bUpdatingFlow, true);
		UpdateCategory(DisplayLevel);
		FMetropiaQuestCategoryFlowState& State = GetState(DisplayLevel);
		if (State.CurrentQuestId.IsNone() && !State.bFinished && (!State.bStarted || State.bWaitingForEntry))
		{
			State.bStarted = true;
			State.bWaitingForEntry = false;
			IssueCurrentStep(DisplayLevel);
		}
	}
	HandleQuestUpdated();
}

bool UMetropiaQuestFlowSubsystem::IssueCurrentStep(EMetropiaQuestDisplayLevel DisplayLevel)
{
	FMetropiaQuestCategoryFlowState& State = GetState(DisplayLevel);
	const TArray<FName>& Ids = GetQuestIds(DisplayLevel);
	if (!Ids.IsValidIndex(State.QuestIndex))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[NextIssue] category=%s result=STOP reason=IndexOutOfRange index=%d count=%d"),
			*UEnum::GetValueAsString(DisplayLevel), State.QuestIndex, Ids.Num());
		State.bFinished = true;
		return false;
	}
	const FName QuestId = Ids[State.QuestIndex];
	UE_LOG(LogMetropiaQuest, Log, TEXT("[NextIssue] quest=%s result=REQUEST index=%d category=%s"),
		*QuestId.ToString(), State.QuestIndex, *UEnum::GetValueAsString(DisplayLevel));
	if (!QuestSubsystem->IssueQuest(QuestId))
	{
		// 외부 콜백이 먼저 발급한 경우 다음 동기화에서 그 항목을 인계받는다.
		State.bFinished = true;
		UE_LOG(LogMetropiaQuest, Warning, TEXT("Quest Flow: could not issue '%s'. Category stopped."), *QuestId.ToString());
		return false;
	}
	State.CurrentQuestId = QuestId;
	State.bFinished = false;
	return true;
}

void UMetropiaQuestFlowSubsystem::HandleQuestUpdated()
{
	if (!bFlowValid || bUpdatingFlow)
	{
		return;
	}
	TGuardValue<bool> Guard(bUpdatingFlow, true);
	UpdateCategory(EMetropiaQuestDisplayLevel::Cooking);
	UpdateCategory(EMetropiaQuestDisplayLevel::Dungeon);
}

void UMetropiaQuestFlowSubsystem::UpdateCategory(EMetropiaQuestDisplayLevel DisplayLevel)
{
	FMetropiaQuestCategoryFlowState& State = GetState(DisplayLevel);
	FName ActiveId;
	for (const FMetropiaActiveQuest& Quest : QuestSubsystem->GetActiveQuests())
	{
		FMetropiaQuestTableRow Row;
		if (QuestSubsystem->GetQuestRow(Quest.QuestId, Row) && Row.DisplayLevel == DisplayLevel)
		{
			ActiveId = Quest.QuestId;
			break;
		}
	}
	if (ActiveId.IsNone())
	{
		if (!State.CurrentQuestId.IsNone())
		{
			UE_LOG(LogMetropiaQuest, Warning, TEXT("[FlowCheck] quest=%s result=STOP reason=ActiveQuestRemovedExternally"), *State.CurrentQuestId.ToString());
			State.CurrentQuestId = NAME_None;
			// 외부 수동 제거는 다음 단계 완료로 취급하지 않는다.
			State.bFinished = true;
		}
		return;
	}
	if (State.CurrentQuestId != ActiveId)
	{
		State.CurrentQuestId = ActiveId;
		State.QuestIndex = GetQuestIds(DisplayLevel).Find(ActiveId);
		State.bStarted = true;
		State.bFinished = false;
		State.bWaitingForEntry = false;
	}
	int32 CurrentCount = 0;
	int32 RequiredCount = 0;
	const bool bProgressAvailable = QuestSubsystem->GetQuestProgress(ActiveId, CurrentCount, RequiredCount);
	const bool bCompleted = QuestSubsystem->IsQuestCompleted(ActiveId);
	UE_LOG(LogMetropiaQuest, Log, TEXT("[CompletionCheck] quest=%s result=%s progressAvailable=%d progress=%d/%d index=%d money=%d"),
		*ActiveId.ToString(), bCompleted ? TEXT("SUCCESS") : TEXT("INCOMPLETE"), bProgressAvailable, CurrentCount, RequiredCount,
		State.QuestIndex, GameProgressSubsystem->GetMoney());
	if (bCompleted)
	{
		AdvanceAfterCompletion(DisplayLevel);
	}
}

void UMetropiaQuestFlowSubsystem::AdvanceAfterCompletion(EMetropiaQuestDisplayLevel DisplayLevel)
{
	FMetropiaQuestCategoryFlowState& State = GetState(DisplayLevel);
	const FName CompletedQuestId = State.CurrentQuestId;
	const TArray<FName>& Ids = GetQuestIds(DisplayLevel);
	FName NextId = State.QuestIndex != INDEX_NONE && Ids.IsValidIndex(State.QuestIndex + 1) ? Ids[State.QuestIndex + 1] : NAME_None;
	FName RestartOtherId;
	for (const FMetropiaQuestMoneyBranch& Branch : FlowData->MoneyBranches)
	{
		if (Branch.AfterQuestId != CompletedQuestId)
		{
			continue;
		}
		// 완료 시점의 보유 금액으로 분기를 확정한다.
		const int32 Money = GameProgressSubsystem->GetMoney();
		if (Money < Branch.RequiredMoney)
		{
			NextId = Branch.BelowMoneyQuestId;
			RestartOtherId = Branch.RepeatOtherCategoryFromQuestId;
		}
		else if (!Branch.AtLeastMoneyQuestId.IsNone())
		{
			NextId = Branch.AtLeastMoneyQuestId;
		}
		UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Flow Money Branch: %s, money=%d target=%d next=%s"), *CompletedQuestId.ToString(), Money, Branch.RequiredMoney, *NextId.ToString());
		UE_LOG(LogMetropiaQuest, Log, TEXT("[MoneyBranch] quest=%s result=%s money=%d requiredMoney=%d shortfall=%lld next=%s repeatOther=%s reason=%s"),
			*CompletedQuestId.ToString(), Money >= Branch.RequiredMoney ? TEXT("SUCCESS") : TEXT("FAIL"), Money, Branch.RequiredMoney,
			FMath::Max<int64>(0, static_cast<int64>(Branch.RequiredMoney) - Money), *NextId.ToString(), *RestartOtherId.ToString(),
			Money >= Branch.RequiredMoney ? TEXT("TargetReached") : TEXT("InsufficientMoney"));
		break;
	}
	// 금액 분기 결과와 별개로 지정된 퀘스트 완료 시 다른 카테고리 시작점을 강제로 바꾼다.
	if (const FMetropiaQuestOtherRestart* Restart = FlowData->OtherCategoryRestarts.FindByPredicate(
		[CompletedQuestId](const FMetropiaQuestOtherRestart& Candidate) { return Candidate.AfterQuestId == CompletedQuestId; }))
	{
		RestartOtherId = Restart->RestartQuestId;
		UE_LOG(LogMetropiaQuest, Log, TEXT("[ForcedRestart] quest=%s result=SET restart=%s"), *CompletedQuestId.ToString(), *Restart->RestartQuestId.ToString());
	}

	UE_LOG(LogMetropiaQuest, Log, TEXT("[Advance] quest=%s result=BEGIN next=%s repeatOther=%s"),
		*CompletedQuestId.ToString(), *NextId.ToString(), *RestartOtherId.ToString());
	// 완료 연출은 UI가 OnQuestCompleted로 따로 재생하므로 퀘스트는 바로 제거하고 다음 퀘스트를 발급한다.
	if (!QuestSubsystem->CompleteQuestWithPresentation(CompletedQuestId))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[Advance] quest=%s result=FAIL reason=NotActiveOrIncomplete next=%s"), *CompletedQuestId.ToString(), *NextId.ToString());
		State.bFinished = true;
		return;
	}
	State.CurrentQuestId = NAME_None;
	State.QuestIndex = NextId.IsNone() ? INDEX_NONE : Ids.Find(NextId);
	State.bFinished = NextId.IsNone();
	UE_LOG(LogMetropiaQuest, Log, TEXT("[Advance] quest=%s result=REMOVED next=%s nextIndex=%d finished=%d"),
		*CompletedQuestId.ToString(), *NextId.ToString(), State.QuestIndex, State.bFinished);
	if (!RestartOtherId.IsNone())
	{
		RestartOtherCategory(RestartOtherId);
	}
	if (!State.bFinished && !State.bWaitingForEntry)
	{
		IssueCurrentStep(DisplayLevel);
	}
}

void UMetropiaQuestFlowSubsystem::RestartOtherCategory(FName QuestId)
{
	FMetropiaQuestTableRow Row;
	if (!QuestSubsystem->GetQuestRow(QuestId, Row))
	{
		return;
	}
	FMetropiaQuestCategoryFlowState& State = GetState(Row.DisplayLevel);
	// 강제 변경이므로 진행 중이던 퀘스트는 완료 연출 없이 제거한다.
	if (!State.CurrentQuestId.IsNone())
	{
		QuestSubsystem->RemoveQuestWithoutPresentation(State.CurrentQuestId);
	}
	State.CurrentQuestId = NAME_None;
	State.QuestIndex = GetQuestIds(Row.DisplayLevel).Find(QuestId);
	State.bFinished = false;
	State.bWaitingForEntry = true;
	EMetropiaQuestDisplayLevel CurrentLevel;
	if (UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(GetGameInstance(), CurrentLevel) && CurrentLevel == Row.DisplayLevel)
	{
		State.bStarted = true;
		State.bWaitingForEntry = false;
		IssueCurrentStep(Row.DisplayLevel);
	}
}
