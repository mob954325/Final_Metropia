#include "MetropiaTutorialSubsystem.h"

bool UMetropiaTutorialSubsystem::IsTutorialCompleted(FName TutorialId) const
{
	if (TutorialId.IsNone())
	{
		return false;
	}

	return CompletedTutorialIds.Contains(TutorialId);
}

void UMetropiaTutorialSubsystem::MarkTutorialCompleted(FName TutorialId)
{
	if (TutorialId.IsNone())
	{
		return;
	}

	CompletedTutorialIds.Add(TutorialId);

	UE_LOG(LogTemp, Log, TEXT("Tutorial Completed: %s"), *TutorialId.ToString());
}

void UMetropiaTutorialSubsystem::ResetTutorial(FName TutorialId)
{
	if (TutorialId.IsNone())
	{
		return;
	}

	CompletedTutorialIds.Remove(TutorialId);

	UE_LOG(LogTemp, Log, TEXT("Tutorial Reset: %s"), *TutorialId.ToString());
}

void UMetropiaTutorialSubsystem::ResetAllTutorials()
{
	CompletedTutorialIds.Empty();

	UE_LOG(LogTemp, Log, TEXT("All Tutorial Progress Reset."));
}