#include "MetropiaGameProgressSubsystem.h"

void UMetropiaGameProgressSubsystem::SetMoney(int32 NewMoney)
{
	UE_LOG(LogTemp, Display, TEXT("Game Progress : Old=%d= -> NewMoney=%d"),Money, NewMoney);
	Money = NewMoney;
}

bool UMetropiaGameProgressSubsystem::TryCompleteGame(int32 TargetMoney)
{
	const bool bAlreadyCompleted = bGameCompleted;
	const bool bCompletedNow = !bAlreadyCompleted && TargetMoney >= 0 && Money >= TargetMoney;
	if (bCompletedNow)
	{
		bGameCompleted = true;
	}

	UE_LOG(LogTemp, Display,
		TEXT("Game completion check: TotalMoney=%d TargetMoney=%d AlreadyCompleted=%s CompletedNow=%s"),
		Money, TargetMoney,
		bAlreadyCompleted ? TEXT("true") : TEXT("false"),
		bCompletedNow ? TEXT("true") : TEXT("false"));
	return bCompletedNow;
}

void UMetropiaGameProgressSubsystem::RegisterCookingLevelVisit()
{
	if (CookingLevelVisitCount < MAX_int32)
	{
		++CookingLevelVisitCount;
	}
}

void UMetropiaGameProgressSubsystem::ResetProgress()
{
	Money = 0;
	bGameCompleted = false;
	CookingLevelVisitCount = 0;
}
