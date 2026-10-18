/**
 * @class : Ability에서 구르기를 관리하는 UMetropiaRollAbility 클래스
 * @authors : 이창진
*/


#include "MetropiaRollAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaRollAbility::UMetropiaRollAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
}

bool UMetropiaRollAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (!bRequireOpenJustDodgeWindow)
	{
		return true;
	}

	// 소비하지 않고 조회만 한다. 실제 소비는 ActivateAbility 안에서 TryConsumeJustDodge가 한다.
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UMetropiaJustDodgeComponent* JustDodge = Avatar ? Avatar->FindComponentByClass<UMetropiaJustDodgeComponent>() : nullptr;
	return JustDodge && JustDodge->HasOpenWindow();
}

void UMetropiaRollAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());
	if (!MetropiaCharacter || !MetropiaCharacter->CanAffordStaminaCost(RollStaminaCost))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->TryConsumeStamina(RollStaminaCost);

	SetCanBeCanceled(false);

	AActor* AvatarActor = MetropiaCharacter;
	if (!AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 구르는 동안은 마우스 쪽으로 몸을 돌리지 않으므로, 지금 바라보는 방향 기준으로 고른 몽타주가 끝까지 맞는다.
	UAnimMontage* RollMontage = nullptr;
	const int32 DirectionIndex = ComputeRollDirectionIndex(MetropiaCharacter->GetLastMovementInputVector(), MetropiaCharacter->GetActorRotation());
	if (DirectionalRollMontages.IsValidIndex(DirectionIndex))
	{
		RollMontage = DirectionalRollMontages[DirectionIndex];
	}

	if (!RollMontage)
	{
		const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
		const FGameplayTag MontageTag = RollMontageTag.IsValid() ? RollMontageTag : GameplayTags.Montage_Roll;
		RollMontage = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag).Montage;
		if (!RollMontage)
		{
			UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaRollAbility: Montage not found for tag [%s]"), *MontageTag.ToString());
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, RollMontage);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnRollFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnRollFinished);

	// 저스트 판정은 여기서 딱 한 번 한다.
	//
	// 이 자리인 이유가 둘이다. 하나, 스태미나를 실제로 낸 뒤여야 한다 -- 못 내서 실패한
	// 구르기가 저스트 보상을 받으면 안 된다. 둘, 실패해서 돌아갈 수 있는 검사를 전부 지난
	// 뒤여야 한다. 몽타주를 못 찾으면 어빌리티가 끝나는데, 그 위에서 창을 소비하면
	// 구르기는 안 나가고 무적과 환급만 받는 상태가 된다.
	//
	// 실패해도 아래로 그냥 흐른다. 일반 구르기 경로는 아무것도 바뀌지 않는다.
	if (UMetropiaJustDodgeComponent* JustDodge = MetropiaCharacter->FindComponentByClass<UMetropiaJustDodgeComponent>())
	{
		if (JustDodge->TryConsumeJustDodge())
		{
			MetropiaCharacter->OnJustDodgeSucceeded(RollStaminaCost);
		}
	}

	// 조준한 채 구르면 블렌드 아웃까지 근접 조준 보정을 멈춰야 착지 때 상체가 젖혀지지 않는다.
	MetropiaCharacter->SetRollMontageForAimHold(RollMontage);

	MontageTask->ReadyForActivation();
}

int32 UMetropiaRollAbility::ComputeRollDirectionIndex(const FVector& WorldMoveInput, const FRotator& Facing)
{
	const FVector LocalInput = FRotator(0.f, Facing.Yaw, 0.f).UnrotateVector(WorldMoveInput);
	if (LocalInput.SizeSquared2D() < KINDA_SMALL_NUMBER)
	{
		return INDEX_NONE;
	}

	// UE는 위에서 볼 때 Yaw가 시계 방향으로 커진다. 그래서 +Y(오른쪽)가 +90도, 인덱스 2다.
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(LocalInput.Y, LocalInput.X));
	const int32 Sector = FMath::RoundToInt(AngleDegrees / 45.f);
	return (Sector + 8) % 8;
}

void UMetropiaRollAbility::OnRollFinished()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}
