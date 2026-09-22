#include "MetropiaHitDofComponent.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

UMetropiaHitDofComponent::UMetropiaHitDofComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 평소에는 꺼져 있다가 첫 피격에 켜진다. 스택이 다 풀리면 스스로 다시 끈다.
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

int32 UMetropiaHitDofComponent::ComputeRemainingStacks(int32 StacksAtLastHit, float TimeSinceLastHit,
	float RecoveryDelay, float RecoveryInterval)
{
	if (StacksAtLastHit <= 0)
	{
		return 0;
	}

	if (TimeSinceLastHit < RecoveryDelay)
	{
		return StacksAtLastHit;
	}

	// 간격이 0 이하면 나눌 수 없다. 회복이 멈춰 화면이 흐린 채로 굳는 것보다는 한 번에 푸는 쪽이 낫다.
	if (RecoveryInterval <= 0.f)
	{
		return 0;
	}

	// RecoveryDelay에 닿는 순간 첫 칸이 빠지고, 그 뒤로 간격마다 한 칸씩 빠진다.
	// KINDA_SMALL_NUMBER를 더하는 것은 Delay + Interval*N이 부동소수 오차로 간격 직전에
	// 떨어져 한 칸을 덜 빼는 일을 막으려는 것이다.
	const float ElapsedSinceRecoveryBegan = TimeSinceLastHit - RecoveryDelay;
	const int32 RecoveredStacks = 1 + FMath::FloorToInt32(
		ElapsedSinceRecoveryBegan / RecoveryInterval + KINDA_SMALL_NUMBER);

	return FMath::Max(0, StacksAtLastHit - RecoveredStacks);
}

float UMetropiaHitDofComponent::StacksToIntensity(int32 Stacks, int32 MaxStacks)
{
	// MaxStacks를 0으로 설정해도 0으로 나누지 않는다.
	if (MaxStacks <= 0)
	{
		return 0.f;
	}

	const int32 ClampedStacks = FMath::Clamp(Stacks, 0, MaxStacks);
	return static_cast<float>(ClampedStacks) / static_cast<float>(MaxStacks);
}

float UMetropiaHitDofComponent::BlendTowards(float Current, float Target, float BlendSpeed, float DeltaTime)
{
	// 속도가 0 이하면 수렴이 영영 끝나지 않는다. 그럴 바에는 바로 목표로 보낸다.
	if (BlendSpeed <= 0.f)
	{
		return Target;
	}

	if (DeltaTime <= 0.f)
	{
		return Current;
	}

	// 프레임이 튀어 DeltaTime이 커져도 1을 넘지 않으므로 목표를 지나치지 않는다.
	const float Alpha = FMath::Clamp(BlendSpeed * DeltaTime, 0.f, 1.f);
	return Current + (Target - Current) * Alpha;
}

void UMetropiaHitDofComponent::AddHitStack()
{
	if (!IsValid(HitDofMPC) || !IsOwnedByPlayer())
	{
		return;
	}

	// 시간이 지나 이미 빠져나간 만큼을 먼저 확정하고 나서 한 칸 올린다.
	// 이걸 건너뛰면 한참 전에 맞은 스택이 되살아나 한 대에 두 칸이 오르는 것처럼 보인다.
	const int32 RemainingStacks = ComputeRemainingStacks(
		StacksAtLastHit, TimeSinceLastHit, RecoveryDelay, RecoveryInterval);

	StacksAtLastHit = FMath::Min(RemainingStacks + 1, FMath::Max(1, MaxStacks));
	TimeSinceLastHit = 0.f;

	SetComponentTickEnabled(true);
}

void UMetropiaHitDofComponent::ClearHitStacks()
{
	StacksAtLastHit = 0;
	TimeSinceLastHit = 0.f;

	// 화면에 남아 있는 흐림은 틱이 부드럽게 걷어낸다. 꺼져 있었다면 켜서 0까지 데려간다.
	if (DisplayedIntensity > 0.f)
	{
		SetComponentTickEnabled(true);
	}
}

bool UMetropiaHitDofComponent::IsOwnedByPlayer() const
{
	// AMetropiaCharacter::OnHit은 적이 맞아도 실행되는데 MPC는 전역이다.
	// 가드가 없으면 적이 맞을 때마다 플레이어 화면이 흐려진다.
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return IsValid(OwnerPawn) && OwnerPawn->IsPlayerControlled();
}

float UMetropiaHitDofComponent::GetCameraFocusDistance()
{
	if (!CachedSpringArm.IsValid())
	{
		const AActor* OwnerActor = GetOwner();
		if (!IsValid(OwnerActor))
		{
			return -1.f;
		}

		CachedSpringArm = OwnerActor->FindComponentByClass<USpringArmComponent>();
	}

	const USpringArmComponent* SpringArm = CachedSpringArm.Get();
	return IsValid(SpringArm) ? SpringArm->TargetArmLength : -1.f;
}

void UMetropiaHitDofComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsValid(HitDofMPC))
	{
		SetComponentTickEnabled(false);
		return;
	}

	TimeSinceLastHit += DeltaTime;

	const int32 RemainingStacks = ComputeRemainingStacks(
		StacksAtLastHit, TimeSinceLastHit, RecoveryDelay, RecoveryInterval);

	const float TargetIntensity = StacksToIntensity(RemainingStacks, MaxStacks);
	DisplayedIntensity = BlendTowards(DisplayedIntensity, TargetIntensity, BlendSpeed, DeltaTime);

	UWorld* World = GetWorld();
	UKismetMaterialLibrary::SetScalarParameterValue(World, HitDofMPC, IntensityParamName, DisplayedIntensity);

	// 조준하면 카메라 프로파일이 스프링암 길이를 바꾼다. 초점이 고정이면 그 순간 캐릭터가 흐려진다.
	if (bTrackCameraFocusDistance)
	{
		const float FocusDistance = GetCameraFocusDistance();
		if (FocusDistance > 0.f)
		{
			UKismetMaterialLibrary::SetScalarParameterValue(World, HitDofMPC, FocusDistanceParamName, FocusDistance);
		}
	}

	// 스택도 없고 화면도 선명해졌으면 더 할 일이 없다. 정확히 0을 써넣고 쉰다.
	// 0을 마지막에 한 번 더 쓰는 것은 수렴이 남긴 잔여 값이 화면에 남지 않게 하려는 것이다.
	if (RemainingStacks <= 0 && DisplayedIntensity <= KINDA_SMALL_NUMBER)
	{
		DisplayedIntensity = 0.f;
		StacksAtLastHit = 0;
		UKismetMaterialLibrary::SetScalarParameterValue(World, HitDofMPC, IntensityParamName, 0.f);
		SetComponentTickEnabled(false);
	}
}
