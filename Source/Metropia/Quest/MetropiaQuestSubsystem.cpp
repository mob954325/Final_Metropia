/*
* [261001] 퀘스트 발급·달성 카운트 관리 서브시스템 추가
* [261006] 발급·제거·카운트 변경 시 OnQuestUpdated 브로드캐스트
* [261006] 퀘스트 발급 실패 시 PrintStringWithClass로 사유 출력
*/
// @date 2026-10-01
// @date 2026-10-06
#include "MetropiaQuestSubsystem.h"

#include "Engine/DataTable.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "MetropiaQuestProgressDataAsset.h"
#include "MetropiaQuestSettings.h"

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
		UE_LOG(LogTemp, Warning, TEXT("Quest: QuestTable is not set in Project Settings."));
	}

	// PIE에서는 에디터에 로드된 에셋을 그대로 쓰므로, 이전 실행의 진행 상태가 남지 않게 비운다.
	if (IsValid(ProgressDataAsset))
	{
		ProgressDataAsset->ActiveQuests.Empty();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest: ProgressDataAsset is not set in Project Settings."));
	}
}

bool UMetropiaQuestSubsystem::IssueQuest(FName QuestId)
{
	if (!IsValid(ProgressDataAsset) || !IsValid(QuestTable))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("IssueQuest Failed: QuestTable or ProgressDataAsset is not set in Project Settings!!"));
		return false;
	}

	if (FindActiveQuest(QuestId) != nullptr)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: '%s' is already active!!"), *QuestId.ToString()));
		return false;
	}

	if (FindQuestRow(QuestId) == nullptr)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, FString::Printf(TEXT("IssueQuest Failed: '%s' is not in QuestTable!!"), *QuestId.ToString()));
		return false;
	}

	FMetropiaActiveQuest& NewQuest = ProgressDataAsset->ActiveQuests.AddDefaulted_GetRef();
	NewQuest.QuestId = QuestId;

	UE_LOG(LogTemp, Log, TEXT("Quest Issued: %s"), *QuestId.ToString());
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

	return ApplyQuestCount(QuestId, Quest->CurrentCount + Amount);
}

bool UMetropiaQuestSubsystem::SetQuestProgress(FName QuestId, int32 NewCount)
{
	return ApplyQuestCount(QuestId, NewCount);
}

bool UMetropiaQuestSubsystem::RemoveQuest(FName QuestId)
{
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
	int32 TargetCount = 0;
	return GetQuestProgress(QuestId, CurrentCount, TargetCount) && CurrentCount >= TargetCount;
}

bool UMetropiaQuestSubsystem::GetQuestProgress(FName QuestId, int32& OutCurrentCount, int32& OutTargetCount) const
{
	const FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Quest == nullptr || Row == nullptr)
	{
		return false;
	}

	OutCurrentCount = Quest->CurrentCount;
	OutTargetCount = Row->TargetCount;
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

bool UMetropiaQuestSubsystem::ApplyQuestCount(FName QuestId, int32 NewCount)
{
	FMetropiaActiveQuest* Quest = FindActiveQuest(QuestId);
	const FMetropiaQuestTableRow* Row = FindQuestRow(QuestId);
	if (Quest == nullptr || Row == nullptr)
	{
		return false;
	}

	const int32 PreviousCount = Quest->CurrentCount;
	Quest->CurrentCount = FMath::Clamp(NewCount, 0, Row->TargetCount);

	UE_LOG(LogTemp, Log, TEXT("Quest Progress: %s (%d/%d)"), *QuestId.ToString(), Quest->CurrentCount, Row->TargetCount);

	// 제한 후 값이 그대로면(이미 목표 도달 등) 갱신 알림을 보내지 않는다.
	if (Quest->CurrentCount != PreviousCount)
	{
		OnQuestUpdated.Broadcast();
	}
	return true;
}
