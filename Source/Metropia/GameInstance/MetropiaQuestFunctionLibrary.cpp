/*
* [261001] 퀘스트 발급·달성 카운트 조작용 정적 함수 라이브러리 추가
*/
// @date 2026-10-01
#include "MetropiaQuestFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"

UMetropiaQuestSubsystem* UMetropiaQuestFunctionLibrary::GetMetropiaQuestSubsystem(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject))
	{
		return nullptr;
	}

	const UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return nullptr;
	}

	return GameInstance->GetSubsystem<UMetropiaQuestSubsystem>();
}

bool UMetropiaQuestFunctionLibrary::IssueQuest(const UObject* WorldContextObject, FName QuestId)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->IssueQuest(QuestId);
}

bool UMetropiaQuestFunctionLibrary::AddQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 Amount)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->AddQuestProgress(QuestId, Amount);
}

bool UMetropiaQuestFunctionLibrary::SetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 NewCount)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->SetQuestProgress(QuestId, NewCount);
}

bool UMetropiaQuestFunctionLibrary::RemoveQuest(const UObject* WorldContextObject, FName QuestId)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->RemoveQuest(QuestId);
}

bool UMetropiaQuestFunctionLibrary::IsQuestActive(const UObject* WorldContextObject, FName QuestId)
{
	const UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->IsQuestActive(QuestId);
}

bool UMetropiaQuestFunctionLibrary::IsQuestCompleted(const UObject* WorldContextObject, FName QuestId)
{
	const UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->IsQuestCompleted(QuestId);
}

bool UMetropiaQuestFunctionLibrary::GetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32& OutCurrentCount, int32& OutTargetCount)
{
	const UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->GetQuestProgress(QuestId, OutCurrentCount, OutTargetCount);
}

bool UMetropiaQuestFunctionLibrary::GetQuestRow(const UObject* WorldContextObject, FName QuestId, FMetropiaQuestTableRow& OutRow)
{
	const UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->GetQuestRow(QuestId, OutRow);
}

TArray<FMetropiaActiveQuest> UMetropiaQuestFunctionLibrary::GetActiveQuests(const UObject* WorldContextObject)
{
	const UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem ? QuestSubsystem->GetActiveQuests() : TArray<FMetropiaActiveQuest>();
}
