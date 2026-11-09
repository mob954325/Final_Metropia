/*
* [261105] 영업·탈출 종료 이벤트를 퀘스트 플로우로 전달
* @date 2026-11-05
* [261001] 퀘스트 발급·달성 카운트 조작용 정적 함수 라이브러리 추가
* [261015] 트리거 도달 알림을 퀘스트 서브시스템으로 전달
* [261015] 상호작용 완료 여부 설정을 퀘스트 서브시스템으로 전달
* [261015] UI·플로우 공용 현재 레벨 판별 및 플로우 서브시스템 조회 추가
* [261015] 몬스터 처치 통지를 퀘스트 서브시스템으로 전달
* [261016] 퀘스트 FadeOut 연출 종료 통지를 퀘스트 서브시스템으로 전달
*/
// @date 2026-10-01
// @date 2026-10-15
#include "MetropiaQuestFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/WorldSettings.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameMode.h"
#include "Metropia/Quest/MetropiaQuestFlowSubsystem.h"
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

UMetropiaQuestFlowSubsystem* UMetropiaQuestFunctionLibrary::GetMetropiaQuestFlowSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = IsValid(World) ? World->GetGameInstance() : nullptr;
	return IsValid(GameInstance) ? GameInstance->GetSubsystem<UMetropiaQuestFlowSubsystem>() : nullptr;
}

bool UMetropiaQuestFunctionLibrary::TryGetCurrentQuestDisplayLevel(const UObject* WorldContextObject, EMetropiaQuestDisplayLevel& OutLevel)
{
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	if (!IsValid(World))
	{
		return false;
	}
	UClass* GameModeClass = nullptr;
	if (const AGameModeBase* GameMode = World->GetAuthGameMode())
	{
		GameModeClass = GameMode->GetClass();
	}
	else if (const AGameStateBase* GameState = World->GetGameState())
	{
		// 클라이언트에는 GameMode 인스턴스가 없으므로 GameState의 클래스 정보를 사용한다.
		GameModeClass = GameState->GameModeClass.Get();
	}
	if (GameModeClass == nullptr)
	{
		if (const AWorldSettings* WorldSettings = World->GetWorldSettings())
		{
			GameModeClass = WorldSettings->DefaultGameMode.Get();
		}
	}
	if (GameModeClass != nullptr && GameModeClass->IsChildOf(AMetropiaDungeonGameMode::StaticClass()))
	{
		OutLevel = EMetropiaQuestDisplayLevel::Dungeon;
		return true;
	}
	if (GameModeClass != nullptr && GameModeClass->IsChildOf(AMeropiaCookingGameMode::StaticClass()))
	{
		OutLevel = EMetropiaQuestDisplayLevel::Cooking;
		return true;
	}
	return false;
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

bool UMetropiaQuestFunctionLibrary::SetQuestFinished(const UObject* WorldContextObject, FName QuestId, bool bFinished)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem && QuestSubsystem->SetQuestFinished(QuestId, bFinished);
}

void UMetropiaQuestFunctionLibrary::NotifyQuestFlowEvent(const UObject* WorldContextObject, EMetropiaQuestFlowEvent Event)
{
	if (UMetropiaQuestFlowSubsystem* FlowSubsystem = GetMetropiaQuestFlowSubsystem(WorldContextObject))
	{
		FlowSubsystem->NotifyFlowEvent(Event);
	}
}

void UMetropiaQuestFunctionLibrary::NotifyQuestFadeOutFinished(const UObject* WorldContextObject, FName QuestId)
{
	if (UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject))
	{
		QuestSubsystem->NotifyQuestFadeOutFinished(QuestId);
	}
}

int32 UMetropiaQuestFunctionLibrary::NotifyMonsterKilled(const UObject* WorldContextObject, FGameplayTag MonsterTag)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem ? QuestSubsystem->NotifyMonsterKilled(MonsterTag) : 0;
}

int32 UMetropiaQuestFunctionLibrary::NotifyQuestTriggerReached(const UObject* WorldContextObject, FName TriggerId)
{
	UMetropiaQuestSubsystem* QuestSubsystem = GetMetropiaQuestSubsystem(WorldContextObject);
	return QuestSubsystem ? QuestSubsystem->NotifyQuestTriggerReached(TriggerId) : 0;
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
