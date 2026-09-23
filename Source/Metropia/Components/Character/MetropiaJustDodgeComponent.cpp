#include "MetropiaJustDodgeComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

UMetropiaJustDodgeComponent::UMetropiaJustDodgeComponent()
{
	// 창 정리는 구르기 순간에 몰아서 한다. 매 프레임 할 일이 없다.
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMetropiaJustDodgeComponent::IsWindowOpen(const float NowSeconds, const float ExpireTimeSeconds)
{
	return NowSeconds <= ExpireTimeSeconds;
}

int32 UMetropiaJustDodgeComponent::PruneExpiredWindows(
	TArray<FMetropiaJustDodgeWindow>& Windows, const float NowSeconds)
{
	return Windows.RemoveAll([NowSeconds](const FMetropiaJustDodgeWindow& Window)
	{
		// 공격자가 사라진 창은 만료 전이어도 지운다. 죽은 적의 공격을 피할 수는 없다.
		return !Window.Attacker.IsValid() || !IsWindowOpen(NowSeconds, Window.ExpireTimeSeconds);
	});
}

bool UMetropiaJustDodgeComponent::IsAttackerInRange(
	const FVector& Attacker, const FVector& Dodger, const float MaxDistance)
{
	// 0 이하면 기능을 끈 것으로 본다. 실수로 0이 들어왔을 때 전체 판정이 되면 안 된다.
	if (MaxDistance <= 0.f)
	{
		return false;
	}

	return FVector::DistSquared2D(Attacker, Dodger) <= FMath::Square(MaxDistance);
}

void UMetropiaJustDodgeComponent::OpenWindow(AActor* Attacker, const float Duration, const float MaxDistance)
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!IsValid(Attacker) || !IsValid(Owner) || !World || Duration <= 0.f)
	{
		return;
	}

	if (!IsAttackerInRange(Attacker->GetActorLocation(), Owner->GetActorLocation(), MaxDistance))
	{
		return;
	}

	const float ExpireTime = World->GetTimeSeconds() + Duration;

	// 같은 적이 다시 열면 갱신만 한다. 같은 공격에 창이 둘 생기면 저스트가 두 번 난다.
	for (FMetropiaJustDodgeWindow& Window : OpenWindows)
	{
		if (Window.Attacker.Get() == Attacker)
		{
			Window.ExpireTimeSeconds = ExpireTime;
			return;
		}
	}

	FMetropiaJustDodgeWindow NewWindow;
	NewWindow.Attacker = Attacker;
	NewWindow.ExpireTimeSeconds = ExpireTime;
	OpenWindows.Add(NewWindow);
}

void UMetropiaJustDodgeComponent::CloseWindow(AActor* Attacker)
{
	if (!Attacker)
	{
		return;
	}

	OpenWindows.RemoveAll([Attacker](const FMetropiaJustDodgeWindow& Window)
	{
		return Window.Attacker.Get() == Attacker;
	});
}

int32 UMetropiaJustDodgeComponent::FindSoonestWindowIndex(const TArray<FMetropiaJustDodgeWindow>& Windows)
{
	if (Windows.Num() == 0)
	{
		return INDEX_NONE;
	}

	int32 SoonestIndex = 0;
	for (int32 Index = 1; Index < Windows.Num(); ++Index)
	{
		if (Windows[Index].ExpireTimeSeconds < Windows[SoonestIndex].ExpireTimeSeconds)
		{
			SoonestIndex = Index;
		}
	}

	return SoonestIndex;
}

bool UMetropiaJustDodgeComponent::TryConsumeJustDodge()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	PruneExpiredWindows(OpenWindows, World->GetTimeSeconds());

	// 만료가 가장 임박한 것을 소비한다. 가장 먼저 닿을 공격을 피한 것으로 본다.
	const int32 SoonestIndex = FindSoonestWindowIndex(OpenWindows);
	if (SoonestIndex == INDEX_NONE)
	{
		return false;
	}

	// 어떤 적의 공격을 흘린 것인지 기억해 둔다. 그 적의 타격은 타이밍과 무관하게 무시한다.
	DodgedAttacker = OpenWindows[SoonestIndex].Attacker;
	DodgedAttackerExpireTimeSeconds = World->GetTimeSeconds() + DodgedAttackerGraceDuration;

	OpenWindows.RemoveAt(SoonestIndex);
	return true;
}

bool UMetropiaJustDodgeComponent::HasOpenWindow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();

	// 여기서는 지우지 않는다(const). 소비 없이 "지금 가능한가"만 답한다.
	for (const FMetropiaJustDodgeWindow& Window : OpenWindows)
	{
		if (Window.Attacker.IsValid() && IsWindowOpen(Now, Window.ExpireTimeSeconds))
		{
			return true;
		}
	}

	return false;
}

bool UMetropiaJustDodgeComponent::ShouldIgnoreAttacker(
	const AActor* DodgedAttacker, const AActor* Attacker,
	const float NowSeconds, const float ExpireTimeSeconds)
{
	// 흘린 적이 없거나 때린 쪽을 모르면 판단할 수 없다. 모르는 것을 무시하면 아무 피해나 새어 나간다.
	if (!DodgedAttacker || !Attacker)
	{
		return false;
	}

	if (DodgedAttacker != Attacker)
	{
		return false;
	}

	// 경계는 아직 유예 안으로 본다. 경계에서 손해 보면 "분명히 피했는데 맞았다"가 된다.
	return NowSeconds <= ExpireTimeSeconds;
}

bool UMetropiaJustDodgeComponent::IsDodgingAttacker(const AActor* Attacker) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	return ShouldIgnoreAttacker(
		DodgedAttacker.Get(), Attacker, World->GetTimeSeconds(), DodgedAttackerExpireTimeSeconds);
}
