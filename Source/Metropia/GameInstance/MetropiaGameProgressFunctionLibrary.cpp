/*
* [261014] 튜토리얼 함수 라이브러리를 이관해 진행 완료 조회·기록·초기화용 정적 함수 구현
*/
// @date 2026-10-14
#include "MetropiaGameProgressFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"

UMetropiaGameProgressSubsystem* UMetropiaGameProgressFunctionLibrary::GetMetropiaGameProgressSubsystem(const UObject* WorldContextObject)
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

	return GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>();
}

bool UMetropiaGameProgressFunctionLibrary::IsProgressCompleted(const UObject* WorldContextObject, FName ProgressId)
{
	const UMetropiaGameProgressSubsystem* GameProgress = GetMetropiaGameProgressSubsystem(WorldContextObject);
	return IsValid(GameProgress) && GameProgress->IsProgressCompleted(ProgressId);
}

bool UMetropiaGameProgressFunctionLibrary::MarkProgressCompleted(const UObject* WorldContextObject, FName ProgressId)
{
	if (ProgressId.IsNone())
	{
		return false;
	}

	UMetropiaGameProgressSubsystem* GameProgress = GetMetropiaGameProgressSubsystem(WorldContextObject);
	if (!IsValid(GameProgress))
	{
		return false;
	}

	GameProgress->MarkProgressCompleted(ProgressId);
	return true;
}

bool UMetropiaGameProgressFunctionLibrary::ResetProgressCompleted(const UObject* WorldContextObject, FName ProgressId)
{
	if (ProgressId.IsNone())
	{
		return false;
	}

	UMetropiaGameProgressSubsystem* GameProgress = GetMetropiaGameProgressSubsystem(WorldContextObject);
	if (!IsValid(GameProgress))
	{
		return false;
	}

	GameProgress->ResetProgressCompleted(ProgressId);
	return true;
}

bool UMetropiaGameProgressFunctionLibrary::ResetAllProgressCompleted(const UObject* WorldContextObject)
{
	UMetropiaGameProgressSubsystem* GameProgress = GetMetropiaGameProgressSubsystem(WorldContextObject);
	if (!IsValid(GameProgress))
	{
		return false;
	}

	GameProgress->ResetAllProgressCompleted();
	return true;
}
