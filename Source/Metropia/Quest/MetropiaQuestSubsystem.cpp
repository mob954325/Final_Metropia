/*
* [261106] 퀘스트 발급과 수동 완료 요청의 성공·실패 원인 로그 추가
* @date 2026-11-06
* [261105] 상호작용 성공 ID와 일치하는 INTERACT 퀘스트 완료 처리 추가
* @date 2026-11-05
* [261103] 진행 중인 퀘스트를 모두 비우는 ResetQuestProgress 추가
* [261023] 외부 완료 설정을 MANUAL로 분리하고 INTERACT 대상 ID를 검증
* [261001] 퀘스트 발급·달성 카운트 관리 서브시스템 추가
* [261006] 발급·제거·카운트 변경 시 OnQuestUpdated 브로드캐스트
* [261006] 퀘스트 발급 실패 시 PrintStringWithClass로 사유 출력
* [261015] 완료타입별 판정 및 트리거·목적지 레벨 이벤트 연동
* [261015] 상호작용 퀘스트의 외부 완료·미완료 설정 처리
* [261015] 카테고리 중복 발급 차단 및 완료 유지 중 외부 변경·제거 차단
* [261015] 몬스터 처치 통지와 인벤토리 보유 수량 기반 아이템 퀘스트 갱신
* [261016] 제거 전 FadeOut 연출 시작·종료 알림 전달
*/
// @date 2026-10-01
// @date 2026-10-06
// @date 2026-10-15
// @date 2026-10-23
// @date 2026-11-03
#include "MetropiaQuestSubsystem.h"

#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "MetropiaQuestProgressDataAsset.h"
#include "MetropiaQuestSettings.h"
#include "MetropiaQuestLog.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY(LogMetropiaQuest);

void UMetropiaQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UMetropiaQuestSettings* Settings = GetDefault<UMetropiaQuestSettings>();
	if (IsValid(Settings))
	{
		QuestTable = Settings->QuestTable.LoadSynchronous();
		ProgressDataAsset = Settings->ProgressDataAsset.LoadSynchronous();
	}

	if (!IsValid(QuestTable))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("Quest: QuestTable is not set in Project Settings."));
	}

	// PIE에서는 에디터에 로드된 에셋을 그대로 쓰므로, 이전 실행의 진행 상태가 남지 않게 비운다.
	if (IsValid(ProgressDataAsset))
	{
		ProgressDataAsset->ActiveQuests.Empty();
	}
	else
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("Quest: ProgressDataAsset is not set in Project Settings."));
	}

	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &UMetropiaQuestSubsystem::HandlePreLoadMap);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMetropiaQuestSubsystem::HandlePostLoadMap);
}

void UMetropiaQuestSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.Remove(PreLoadMapHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	PendingSceneChangeQuests.Empty();
	SetItemCountInventory(nullptr);
	Super::Deinitialize();
}

bool UMetropiaQuestSubsystem::IssueQuest(FName QuestId)
{
	UE_LOG(LogMetropiaQuest, Log, TEXT("[Issue] quest=%s result=REQUEST table=%s progress=%s"),
		*QuestId.ToString(), *GetPathNameSafe(QuestTable), *GetPathNameSafe(ProgressDataAsset));
	if (!IsValid(ProgressDataAsset) || !IsValid(QuestTable))
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[Issue] quest=%s result=FAIL reason=MissingTableOrProgressAsset"), *QuestId.ToString());
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("IssueQuest Failed: QuestTable or ProgressDataAsset is not set in Project Settings!!"));
		return false;
	}

	if (FindActiveQuest(QuestId) != nullptr)
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[Issue] quest=%s result=FAIL reason=AlreadyActive"), *QuestId.ToString());
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: '%s' is already active!!"), *QuestId.ToString()));
		return false;
	}

	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Row == nullptr)
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[Issue] quest=%s result=FAIL reason=MissingTableRow"), *QuestId.ToString());
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: '%s' is not in QuestTable!!"), *QuestId.ToString()));
		return false;
	}

	const bool bValidCondition =
		((Row->CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT || Row->CompleteType == EMetropiaQuestCompleteType::KILL_COUNT) && Row->Count >= 1) ||
		(Row->CompleteType == EMetropiaQuestCompleteType::REACH_POSITION && !Row->TargetTriggerId.IsNone()) ||
		(Row->CompleteType == EMetropiaQuestCompleteType::SCENE_CHANGE && !Row->TargetLevelName.IsNone()) ||
		(Row->CompleteType == EMetropiaQuestCompleteType::INTERACT && !Row->InteractionId.IsNone()) ||
		Row->CompleteType == EMetropiaQuestCompleteType::MANUAL;
	if (!bValidCondition)
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[Issue] quest=%s result=FAIL reason=InvalidCompletionCondition type=%s count=%d interaction=%s trigger=%s level=%s"),
			*QuestId.ToString(), *UEnum::GetValueAsString(Row->CompleteType), Row->Count, *Row->InteractionId.ToString(), *Row->TargetTriggerId.ToString(), *Row->TargetLevelName.ToString());
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: '%s' has an invalid completion condition!!"), *QuestId.ToString()));
		return false;
	}

	for (const FMetropiaActiveQuest& ActiveQuest : ProgressDataAsset->ActiveQuests)
	{
		const FMetropiaQuestTableRow* ActiveRow = FindQuestRow(ActiveQuest.QuestId);
		if (ActiveRow != nullptr && ActiveRow->DisplayLevel == Row->DisplayLevel)
		{
			UE_LOG(LogMetropiaQuest, Warning, TEXT("[Issue] quest=%s result=FAIL reason=CategoryOccupied active=%s category=%s"),
				*QuestId.ToString(), *ActiveQuest.QuestId.ToString(), *UEnum::GetValueAsString(Row->DisplayLevel));
			UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: category already has active quest '%s'!!"), *ActiveQuest.QuestId.ToString()));
			return false;
		}
	}

	FMetropiaActiveQuest& NewQuest = ProgressDataAsset->ActiveQuests.AddDefaulted_GetRef();
	NewQuest.QuestId = QuestId;
	if (Row->CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT)
	{
		// 발급 전부터 보유한 아이템도 인정한다. 발급 알림 한 번에 진행값까지 반영한다.
		NewQuest.CurrentCount = FMath::Min(CountOwnedItems(Row->TargetItemTags), GetRequiredCount(*Row));
	}

	UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Issued: %s"), *QuestId.ToString());
	UE_LOG(LogMetropiaQuest, Log, TEXT("[Issue] quest=%s result=SUCCESS type=%s category=%s progress=%d/%d interaction=%s"),
		*QuestId.ToString(), *UEnum::GetValueAsString(Row->CompleteType), *UEnum::GetValueAsString(Row->DisplayLevel), NewQuest.CurrentCount, GetRequiredCount(*Row), *Row->InteractionId.ToString());
	OnQuestUpdated.Broadcast();
	return true;
}

bool UMetropiaQuestSubsystem::AddQuestProgress(FName QuestId, int32 Amount)
{
	const FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	if (Quest == nullptr)
	{
		return false;
	}

	return ApplyQuestCount(QuestId, static_cast<int64>(Quest->CurrentCount) + Amount);
}

bool UMetropiaQuestSubsystem::SetQuestProgress(FName QuestId, int32 NewCount)
{
	return ApplyQuestCount(QuestId, NewCount);
}

bool UMetropiaQuestSubsystem::SetQuestFinished(FName QuestId, bool bFinished)
{
	FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Quest == nullptr || Row == nullptr || Row->CompleteType != EMetropiaQuestCompleteType::MANUAL)
	{
		UE_LOG(LogMetropiaQuest, Warning, TEXT("[ManualCompletion] quest=%s result=FAIL active=%d rowFound=%d type=%s requestedFinished=%d"),
			*QuestId.ToString(), Quest != nullptr, Row != nullptr, Row ? *UEnum::GetValueAsString(Row->CompleteType) : TEXT("Missing"), bFinished);
		return false;
	}

	const int32 NewCount = bFinished ? 1 : 0;
	if (Quest->bCompletionLocked)
	{
		UE_LOG(LogMetropiaQuest, Log, TEXT("[ManualCompletion] quest=%s result=%s reason=CompletionLocked current=%d requested=%d"),
			*QuestId.ToString(), Quest->CurrentCount == NewCount ? TEXT("SUCCESS") : TEXT("FAIL"), Quest->CurrentCount, NewCount);
		return Quest->CurrentCount == NewCount;
	}
	UE_LOG(LogMetropiaQuest, Log, TEXT("[ManualCompletion] quest=%s result=SUCCESS previous=%d requested=%d changed=%d"),
		*QuestId.ToString(), Quest->CurrentCount, NewCount, Quest->CurrentCount != NewCount);
	if (Quest->CurrentCount != NewCount)
	{
		Quest->CurrentCount = NewCount;
		UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Finished State: %s (%s)"), *QuestId.ToString(), bFinished ? TEXT("Completed") : TEXT("Incomplete"));
		OnQuestUpdated.Broadcast();
	}
	return true;
}

int32 UMetropiaQuestSubsystem::NotifyQuestTriggerReached(FName TriggerId)
{
	return CompleteEventQuests(EMetropiaQuestCompleteType::REACH_POSITION, TriggerId, GetActiveQuests());
}

void UMetropiaQuestSubsystem::NotifyQuestFadeOutStarted(FName QuestId)
{
	OnQuestFadeOutStarted.Broadcast(QuestId);
}

int32 UMetropiaQuestSubsystem::NotifyQuestInteractionSucceeded(FName InteractionId, const TArray<FMetropiaActiveQuest>& EligibleQuests)
{
	return CompleteEventQuests(EMetropiaQuestCompleteType::INTERACT, InteractionId, EligibleQuests);
}

void UMetropiaQuestSubsystem::NotifyQuestFadeOutFinished(FName QuestId)
{
	OnQuestFadeOutFinished.Broadcast(QuestId);
}

int32 UMetropiaQuestSubsystem::NotifyMonsterKilled(FGameplayTag MonsterTag)
{
	if (!IsValid(ProgressDataAsset))
	{
		return 0;
	}

	int32 UpdatedCount = 0;
	for (FMetropiaActiveQuest& Quest : ProgressDataAsset->ActiveQuests)
	{
		const FMetropiaQuestTableRow* Row = FindQuestRow(Quest.QuestId);
		if (Row == nullptr || Row->CompleteType != EMetropiaQuestCompleteType::KILL_COUNT || Quest.bCompletionLocked ||
			Quest.CurrentCount >= GetRequiredCount(*Row))
		{
			continue;
		}
		if (Row->TargetMonsterTag.IsValid() && !MonsterTag.MatchesTag(Row->TargetMonsterTag))
		{
			continue;
		}

		++Quest.CurrentCount;
		++UpdatedCount;
		UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Kill Progress: %s (%d/%d, monster: %s)"), *Quest.QuestId.ToString(), Quest.CurrentCount, GetRequiredCount(*Row), *MonsterTag.ToString());
	}

	// 모든 항목을 처리한 뒤 알린다. 콜백에서 발급·제거해도 순회 중 참조가 깨지지 않는다.
	if (UpdatedCount > 0)
	{
		OnQuestUpdated.Broadcast();
	}
	return UpdatedCount;
}

void UMetropiaQuestSubsystem::SetItemCountInventory(UInv_InventoryComponent* Inventory)
{
	if (UInv_InventoryComponent* PreviousInventory = ItemCountInventory.Get())
	{
		PreviousInventory->OnItemAdded.RemoveDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
		PreviousInventory->OnItemRemoved.RemoveDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
		PreviousInventory->OnItemChanged.RemoveDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
	}

	ItemCountInventory = Inventory;
	if (!IsValid(Inventory))
	{
		return;
	}

	// OnStackChange는 수량 반영 전에 호출되므로 구독하지 않는다. 스택 추가는 반영 후 OnItemChanged로 알린다.
	Inventory->OnItemAdded.AddUniqueDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
	Inventory->OnItemRemoved.AddUniqueDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
	Inventory->OnItemChanged.AddUniqueDynamic(this, &UMetropiaQuestSubsystem::HandleInventoryItemChanged);
	RefreshItemCountQuests();
}

void UMetropiaQuestSubsystem::HandleInventoryItemChanged(UInv_InventoryItem* Item)
{
	RefreshItemCountQuests();
}

int32 UMetropiaQuestSubsystem::CountOwnedItems(const FGameplayTagContainer& ItemTags) const
{
	const UInv_InventoryComponent* Inventory = ItemCountInventory.Get();
	if (!IsValid(Inventory))
	{
		return 0;
	}

	int32 OwnedCount = 0;
	for (const UInv_InventoryItem* Item : Inventory->GetAllItems())
	{
		if (!IsValid(Item) || (!ItemTags.IsEmpty() && !Item->GetItemManifest().GetItemType().MatchesAny(ItemTags)))
		{
			continue;
		}
		// 인벤토리의 CountItemsByType과 같은 방식으로 스택은 수량, 비스택은 1개로 센다.
		OwnedCount += Item->IsStackable() ? FMath::Max(0, Item->GetTotalStackCount()) : 1;
	}
	return OwnedCount;
}

void UMetropiaQuestSubsystem::RefreshItemCountQuests()
{
	if (!IsValid(ProgressDataAsset) || !ItemCountInventory.IsValid())
	{
		return;
	}

	bool bChanged = false;
	for (FMetropiaActiveQuest& Quest : ProgressDataAsset->ActiveQuests)
	{
		const FMetropiaQuestTableRow* Row = FindQuestRow(Quest.QuestId);
		if (Row == nullptr || Row->CompleteType != EMetropiaQuestCompleteType::ITEM_COUNT || Quest.bCompletionLocked)
		{
			continue;
		}

		const int32 NewCount = FMath::Min(CountOwnedItems(Row->TargetItemTags), GetRequiredCount(*Row));
		if (Quest.CurrentCount != NewCount)
		{
			Quest.CurrentCount = NewCount;
			bChanged = true;
			UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Item Progress: %s (%d/%d)"), *Quest.QuestId.ToString(), Quest.CurrentCount, GetRequiredCount(*Row));
		}
	}

	if (bChanged)
	{
		OnQuestUpdated.Broadcast();
	}
}

bool UMetropiaQuestSubsystem::RemoveQuest(FName QuestId)
{
	return RemoveQuestInternal(QuestId, false);
}

bool UMetropiaQuestSubsystem::LockQuestCompletion(FName QuestId)
{
	FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	if (Quest == nullptr || !IsQuestCompleted(QuestId))
	{
		return false;
	}
	Quest->bCompletionLocked = true;
	return true;
}

bool UMetropiaQuestSubsystem::RemoveQuestInternal(FName QuestId, bool bAllowLocked)
{
	const FMetropiaActiveQuest* ActiveQuest = FindActiveQuest(QuestId);
	if (ActiveQuest == nullptr || (ActiveQuest->bCompletionLocked && !bAllowLocked))
	{
		return false;
	}
	if (!IsValid(ProgressDataAsset))
	{
		return false;
	}

	const int32 RemovedCount = ProgressDataAsset->ActiveQuests.RemoveAll([QuestId](const FMetropiaActiveQuest& Quest)
	{
		return Quest.QuestId == QuestId;
	});

	if (RemovedCount > 0)
	{
		// 전환 도중 제거한 퀘스트를 같은 ID로 재발급해도 이번 전환을 소급 적용하지 않는다.
		PendingSceneChangeQuests.RemoveAll([QuestId](const FMetropiaActiveQuest& Quest)
		{
			return Quest.QuestId == QuestId;
		});
		OnQuestUpdated.Broadcast();
		return true;
	}

	return false;
}

bool UMetropiaQuestSubsystem::IsQuestActive(FName QuestId) const
{
	return FindActiveQuest(QuestId) != nullptr;
}

bool UMetropiaQuestSubsystem::IsQuestCompleted(FName QuestId) const
{
	int32 CurrentCount = 0;
	int32 RequiredCount = 0;
	return GetQuestProgress(QuestId, CurrentCount, RequiredCount) && RequiredCount > 0 && CurrentCount >= RequiredCount;
}

bool UMetropiaQuestSubsystem::GetQuestProgress(FName QuestId, int32& OutCurrentCount, int32& OutTargetCount) const
{
	OutCurrentCount = 0;
	OutTargetCount = 0;
	const FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Quest == nullptr || Row == nullptr)
	{
		return false;
	}

	OutCurrentCount = Quest->CurrentCount;
	OutTargetCount = GetRequiredCount(*Row);
	return true;
}

bool UMetropiaQuestSubsystem::GetQuestRow(FName QuestId, FMetropiaQuestTableRow& OutRow) const
{
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Row == nullptr)
	{
		return false;
	}

	OutRow = *Row;
	return true;
}

TArray<FMetropiaActiveQuest> UMetropiaQuestSubsystem::GetActiveQuests() const
{
	return IsValid(ProgressDataAsset) ? ProgressDataAsset->ActiveQuests : TArray<FMetropiaActiveQuest>();
}

void UMetropiaQuestSubsystem::ResetQuestProgress()
{
	if (!IsValid(ProgressDataAsset) || ProgressDataAsset->ActiveQuests.IsEmpty())
	{
		return;
	}

	ProgressDataAsset->ActiveQuests.Empty();
	UE_LOG(LogMetropiaQuest, Log, TEXT("Quest: all active quests reset."));
	OnQuestUpdated.Broadcast();
}

const FMetropiaQuestTableRow* UMetropiaQuestSubsystem::FindQuestRow(FName QuestId) const
{
	if (!IsValid(QuestTable) || QuestId.IsNone())
	{
		return nullptr;
	}

	return QuestTable->FindRow<FMetropiaQuestTableRow>(QuestId, TEXT("UMetropiaQuestSubsystem::FindQuestRow"), false);
}

FMetropiaActiveQuest* UMetropiaQuestSubsystem::FindActiveQuest(FName QuestId)
{
	if (!IsValid(ProgressDataAsset) || QuestId.IsNone())
	{
		return nullptr;
	}

	return ProgressDataAsset->ActiveQuests.FindByPredicate([QuestId](const FMetropiaActiveQuest& Quest)
	{
		return Quest.QuestId == QuestId;
	});
}

const FMetropiaActiveQuest* UMetropiaQuestSubsystem::FindActiveQuest(FName QuestId) const
{
	return const_cast<UMetropiaQuestSubsystem*>(this)->FindActiveQuest(QuestId);
}

int32 UMetropiaQuestSubsystem::GetRequiredCount(const FMetropiaQuestTableRow& Row) const
{
	switch (Row.CompleteType)
	{
	case EMetropiaQuestCompleteType::ITEM_COUNT:
	case EMetropiaQuestCompleteType::KILL_COUNT:
		return FMath::Max(1, Row.Count);
	case EMetropiaQuestCompleteType::REACH_POSITION:
	case EMetropiaQuestCompleteType::SCENE_CHANGE:
	case EMetropiaQuestCompleteType::INTERACT:
	case EMetropiaQuestCompleteType::MANUAL:
		return 1;
	default:
		return 0;
	}
}

bool UMetropiaQuestSubsystem::ApplyQuestCount(FName QuestId, int64 NewCount)
{
	FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Quest == nullptr || Row == nullptr ||
		(Row->CompleteType != EMetropiaQuestCompleteType::ITEM_COUNT && Row->CompleteType != EMetropiaQuestCompleteType::KILL_COUNT))
	{
		return false;
	}

	const int32 PreviousCount = Quest->CurrentCount;
	const int32 RequiredCount = GetRequiredCount(*Row);
	const int32 ClampedCount = static_cast<int32>(FMath::Clamp<int64>(NewCount, 0, RequiredCount));
	if (Quest->bCompletionLocked)
	{
		return Quest->CurrentCount == ClampedCount;
	}
	Quest->CurrentCount = ClampedCount;

	UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Progress: %s (%d/%d)"), *QuestId.ToString(), Quest->CurrentCount, RequiredCount);

	// 제한 후 값이 그대로면(이미 목표 도달 등) 갱신 알림을 보내지 않는다.
	if (Quest->CurrentCount != PreviousCount)
	{
		OnQuestUpdated.Broadcast();
	}
	return true;
}

int32 UMetropiaQuestSubsystem::CompleteEventQuests(EMetropiaQuestCompleteType CompleteType, FName TargetName, const TArray<FMetropiaActiveQuest>& EligibleQuests)
{
	UE_LOG(LogMetropiaQuest, Log, TEXT("[TargetEvent] type=%s target=%s eligibleCount=%d result=RECEIVED"),
		*UEnum::GetValueAsString(CompleteType), *TargetName.ToString(), EligibleQuests.Num());
	if (TargetName.IsNone() ||
		(CompleteType != EMetropiaQuestCompleteType::REACH_POSITION && CompleteType != EMetropiaQuestCompleteType::SCENE_CHANGE &&
		 CompleteType != EMetropiaQuestCompleteType::INTERACT))
	{
		return 0;
	}

	int32 CompletedCount = 0;
	for (const FMetropiaActiveQuest& EligibleQuest : EligibleQuests)
	{
		FMetropiaActiveQuest* Quest = FindActiveQuest(EligibleQuest.QuestId);
		const FMetropiaQuestTableRow* Row = FindQuestRow(EligibleQuest.QuestId);
		if (Quest == nullptr || Row == nullptr || Row->CompleteType != CompleteType || Quest->bCompletionLocked || Quest->CurrentCount >= 1)
		{
			continue;
		}

		const FName ExpectedName = CompleteType == EMetropiaQuestCompleteType::INTERACT ? Row->InteractionId
			: (CompleteType == EMetropiaQuestCompleteType::REACH_POSITION ? Row->TargetTriggerId : Row->TargetLevelName);
		UE_LOG(LogMetropiaQuest, Log, TEXT("[TargetCheck] quest=%s type=%s expected=%s actual=%s result=%s"),
			*Quest->QuestId.ToString(), *UEnum::GetValueAsString(CompleteType), *ExpectedName.ToString(), *TargetName.ToString(),
			ExpectedName == TargetName ? TEXT("SUCCESS") : TEXT("FAIL"));
		if (ExpectedName == TargetName)
		{
			Quest->CurrentCount = 1;
			++CompletedCount;
			UE_LOG(LogMetropiaQuest, Log, TEXT("Quest Completed: %s (target: %s)"), *Quest->QuestId.ToString(), *TargetName.ToString());
		}
	}

	// 모든 항목을 처리한 뒤 알린다. UI/BP가 콜백에서 퀘스트를 발급·제거해도 순회 중 참조가 깨지지 않는다.
	if (CompletedCount > 0)
	{
		OnQuestUpdated.Broadcast();
	}
	return CompletedCount;
}

void UMetropiaQuestSubsystem::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	if (WorldContext.OwningGameInstance == GetGameInstance())
	{
		PendingSceneChangeQuests = GetActiveQuests();
	}
}

void UMetropiaQuestSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!IsValid(LoadedWorld) || !LoadedWorld->IsGameWorld() || LoadedWorld->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	const FName LevelName(*UWorld::RemovePIEPrefix(LoadedWorld->GetMapName()));
	const TArray<FMetropiaActiveQuest> EligibleQuests = MoveTemp(PendingSceneChangeQuests);
	PendingSceneChangeQuests.Empty();
	CompleteEventQuests(EMetropiaQuestCompleteType::SCENE_CHANGE, LevelName, EligibleQuests);
}
