/*
* [261006] 튜토리얼 서브시스템 조회 및 완료 상태 관리 정적 함수 구현
* @date 2026-10-06
*/
#include "MetropiaTutorialFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/SubSystem/MetropiaTutorialSubsystem.h"

UMetropiaTutorialSubsystem* UMetropiaTutorialFunctionLibrary::GetMetropiaTutorialSubsystem(const UObject* WorldContextObject)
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

	return GameInstance->GetSubsystem<UMetropiaTutorialSubsystem>();
}

bool UMetropiaTutorialFunctionLibrary::IsTutorialCompleted(const UObject* WorldContextObject, FName TutorialId)
{
	const UMetropiaTutorialSubsystem* TutorialSubsystem = GetMetropiaTutorialSubsystem(WorldContextObject);
	return IsValid(TutorialSubsystem) && TutorialSubsystem->IsTutorialCompleted(TutorialId);
}

bool UMetropiaTutorialFunctionLibrary::MarkTutorialCompleted(const UObject* WorldContextObject, FName TutorialId)
{
	if (TutorialId.IsNone())
	{
		return false;
	}

	UMetropiaTutorialSubsystem* TutorialSubsystem = GetMetropiaTutorialSubsystem(WorldContextObject);
	if (!IsValid(TutorialSubsystem))
	{
		return false;
	}

	TutorialSubsystem->MarkTutorialCompleted(TutorialId);
	return true;
}

bool UMetropiaTutorialFunctionLibrary::ResetTutorial(const UObject* WorldContextObject, FName TutorialId)
{
	if (TutorialId.IsNone())
	{
		return false;
	}

	UMetropiaTutorialSubsystem* TutorialSubsystem = GetMetropiaTutorialSubsystem(WorldContextObject);
	if (!IsValid(TutorialSubsystem))
	{
		return false;
	}

	TutorialSubsystem->ResetTutorial(TutorialId);
	return true;
}

bool UMetropiaTutorialFunctionLibrary::ResetAllTutorials(const UObject* WorldContextObject)
{
	UMetropiaTutorialSubsystem* TutorialSubsystem = GetMetropiaTutorialSubsystem(WorldContextObject);
	if (!IsValid(TutorialSubsystem))
	{
		return false;
	}

	TutorialSubsystem->ResetAllTutorials();
	return true;
}
