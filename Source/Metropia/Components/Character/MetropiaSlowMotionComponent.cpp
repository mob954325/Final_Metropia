#include "MetropiaSlowMotionComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

UMetropiaSlowMotionComponent::UMetropiaSlowMotionComponent()
{
	// 연출이 도는 동안만 틱이 필요하다. 시작할 때 켜고 끝날 때 끈다.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UMetropiaSlowMotionComponent::SanitizeTimeDilation(const float InTimeDilation)
{
	// 0이 그대로 들어가면 게임이 영구히 멈춰 되살아날 방법이 없다. 1을 넘으면 가속이 되므로 함께 막는다.
	return FMath::Clamp(InTimeDilation, 0.01f, 1.0f);
}

float UMetropiaSlowMotionComponent::ComputeOwnerTimeDilation(
	const float ElapsedSeconds, const float FreezeDuration,
	const float TotalDuration, const float EscapeTimeDilation)
{
	// 연출이 끝났으면 반드시 1.0이다. 안 돌려주면 캐릭터가 빨라진 채로 굳는다.
	if (ElapsedSeconds >= TotalDuration)
	{
		return 1.0f;
	}

	// 멈칫 구간에서는 보정하지 않는다. 소유자도 전역을 그대로 맞아야 "멈칫"으로 보인다.
	if (ElapsedSeconds < FreezeDuration)
	{
		return 1.0f;
	}

	return EscapeTimeDilation;
}

void UMetropiaSlowMotionComponent::TriggerSlowMotion()
{
	const UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !IsValid(Owner))
	{
		return;
	}

	// 실제 시간으로 잰다. 전역 배율을 낮출 것이므로 게임 시간으로 재면 설정값이 늘어난다.
	StartRealTimeSeconds = World->GetRealTimeSeconds();
	bSlowMotionActive = true;

	UGameplayStatics::SetGlobalTimeDilation(this, SanitizeTimeDilation(SlowedTimeDilation));
	Owner->CustomTimeDilation = 1.0f;

	SetComponentTickEnabled(true);
}

void UMetropiaSlowMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!bSlowMotionActive || !World || !IsValid(Owner))
	{
		return;
	}

	const float Elapsed = World->GetRealTimeSeconds() - StartRealTimeSeconds;

	if (Elapsed >= TotalDuration)
	{
		RestoreTimeDilation();
		return;
	}

	Owner->CustomTimeDilation =
		ComputeOwnerTimeDilation(Elapsed, FreezeDuration, TotalDuration, EscapeTimeDilation);
}

void UMetropiaSlowMotionComponent::CancelSlowMotion()
{
	if (bSlowMotionActive)
	{
		RestoreTimeDilation();
	}
}

void UMetropiaSlowMotionComponent::RestoreTimeDilation()
{
	bSlowMotionActive = false;
	SetComponentTickEnabled(false);

	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);

	if (AActor* Owner = GetOwner())
	{
		Owner->CustomTimeDilation = 1.0f;
	}
}

void UMetropiaSlowMotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 전역 배율을 낮춘 채 PIE가 끝나면 다음 세션까지 느린 상태가 이어질 수 있다. 반드시 되돌린다.
	if (bSlowMotionActive)
	{
		RestoreTimeDilation();
	}

	Super::EndPlay(EndPlayReason);
}
