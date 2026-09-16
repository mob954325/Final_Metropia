#include "MetropiaHitStopComponent.h"

#include "GameFramework/Actor.h"
#include "TimerManager.h"

UMetropiaHitStopComponent::UMetropiaHitStopComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

float UMetropiaHitStopComponent::SanitizeTimeDilation(float InTimeDilation)
{
	// 0이 그대로 들어가면 액터가 영구히 멈춘다. 1을 넘으면 히트스톱이 아니라 가속이 되므로 함께 막는다.
	return FMath::Clamp(InTimeDilation, 0.01f, 1.0f);
}

void UMetropiaHitStopComponent::TriggerHitStop()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (StopDuration <= 0.f)
	{
		return;
	}

	// 연사로 히트스톱이 겹칠 때, 이미 늦춰진 배율을 원래 값으로 착각해 캐시하면 복구가 되지 않는다.
	if (!bHitStopActive)
	{
		CachedTimeDilation = Owner->CustomTimeDilation;
		bHitStopActive = true;
	}

	Owner->CustomTimeDilation = SanitizeTimeDilation(StoppedTimeDilation);

	// 같은 핸들로 다시 세팅하면 남은 시간이 갱신된다. 중첩 피격이면 마지막 타격 기준으로 풀린다.
	World->GetTimerManager().SetTimer(
		HitStopTimerHandle,
		this,
		&UMetropiaHitStopComponent::RestoreTimeDilation,
		StopDuration,
		false);
}

void UMetropiaHitStopComponent::CancelHitStop()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitStopTimerHandle);
	}

	RestoreTimeDilation();
}

void UMetropiaHitStopComponent::RestoreTimeDilation()
{
	if (!bHitStopActive)
	{
		return;
	}

	if (AActor* Owner = GetOwner())
	{
		Owner->CustomTimeDilation = CachedTimeDilation;
	}

	bHitStopActive = false;
}

void UMetropiaHitStopComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 히트스톱이 걸린 채로 파괴되면 풀에서 재사용될 때 늦춰진 배율이 남을 수 있다.
	CancelHitStop();

	Super::EndPlay(EndPlayReason);
}
