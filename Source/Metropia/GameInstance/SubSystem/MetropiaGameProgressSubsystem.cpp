/*
* [261103] 완료 ID까지 모두 초기화하는 ResetAllProgress 추가
* [261028] 소지금 변경과 새 게임 초기화 시 변경 알림 전송
* [261014] 튜토리얼 서브시스템의 완료 ID 기록 기능(Is/Mark/Reset…ProgressCompleted)을 이관
*/
// @date 2026-10-14
// @date 2026-10-28
// @date 2026-11-03
#include "MetropiaGameProgressSubsystem.h"

void UMetropiaGameProgressSubsystem::SetMoney(int32 NewMoney)
{
	if (Money == NewMoney)
	{
		return;
	}

	UE_LOG(LogTemp, Display, TEXT("Game Progress : Old=%d= -> NewMoney=%d"),Money, NewMoney);
	Money = NewMoney;
	OnMoneyChanged.Broadcast();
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
	bGameCompleted = false;
	bAdditionalGoalProcessed = false;
	bAdditionalGoalPending = false;
	CookingLevelVisitCount = 0;
	bCookingBusinessStarted = false;
	SetMoney(0);
	OnProgressReset.Broadcast();
}

void UMetropiaGameProgressSubsystem::ResetAllProgress()
{
	// 완료 ID를 먼저 비워야 OnProgressReset을 받는 쪽이 초기화된 상태를 본다.
	ResetAllProgressCompleted();
	ResetProgress();
}

bool UMetropiaGameProgressSubsystem::IsProgressCompleted(FName ProgressId) const
{
	if (ProgressId.IsNone())
	{
		return false;
	}

	return CompletedProgressIds.Contains(ProgressId);
}

void UMetropiaGameProgressSubsystem::MarkProgressCompleted(FName ProgressId)
{
	if (ProgressId.IsNone())
	{
		return;
	}

	CompletedProgressIds.Add(ProgressId);

	UE_LOG(LogTemp, Log, TEXT("Progress Completed: %s"), *ProgressId.ToString());
}

void UMetropiaGameProgressSubsystem::ResetProgressCompleted(FName ProgressId)
{
	if (ProgressId.IsNone())
	{
		return;
	}

	CompletedProgressIds.Remove(ProgressId);

	UE_LOG(LogTemp, Log, TEXT("Progress Completed Reset: %s"), *ProgressId.ToString());
}

void UMetropiaGameProgressSubsystem::ResetAllProgressCompleted()
{
	CompletedProgressIds.Empty();

	UE_LOG(LogTemp, Log, TEXT("All Completed Progress Reset."));
}
