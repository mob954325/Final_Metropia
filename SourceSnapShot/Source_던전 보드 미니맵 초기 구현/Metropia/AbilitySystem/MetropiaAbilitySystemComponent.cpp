/**
 * @class : GAS의 Ability, 입력, Effect, Tag 흐름을 관리하는 AbilitySystemComponent 클래스
 * @details :
 * 		1. ASC는 Ability를 부여하고, 입력을 받아 활성화하며, Effect와 Tag 상태를 함께 관리합니다
 * 		2. GAS의 주요 개념은 다음과 같습니다						(파이어볼 예제)
 * 				A) Ability			:	스킬 실행			(파이어볼을 발사한다)
 * 				B) Effect			:	스킬의 결과			(데미지 100을 적용한다)
 * 				C) AttributeSet		:	수치 보관/변경		(적 HP가 500에서 400이 된다)
 * 				D) Tag				:	상태/분류/입력 구분	(화염 스킬인지, 기절 상태인지, 1번 슬롯 입력인지)
 * 				E) Execution/MMC	:	계산식				(치명타, 저항, 방어력을 반영해 최종 데미지를 계산한다)
 * 				F) ASC(지금 여기)	:	전체 흐름 관리		(위 요소들을 연결하고 실행을 조율한다)
 * 		3. 보통의 흐름은 다음과 같습니다
 * 				입력/조건 확인 → GameAbility 실행 → 판정 → Effect 적용 → AttributeSet 수치 변경
 * 		4. Tag와 Execution/MMC는 필요할 때 위 흐름에 붙어서 함께 동작합니다
 * @authors : 이창진
 */



#include "MetropiaAbilitySystemComponent.h"

#include "Abilities/GameplayAbility.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "Metropia/AbilitySystem/Ability/MetropiaMeleeAttack.h"
#include "Metropia/AbilitySystem/Ability/MetropiaRangedAttack.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

void UMetropiaAbilitySystemComponent::AddCharacterAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupAbilities)
{
	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}

		FGameplayAbilitySpec AbilitySpec(AbilityClass, 1);
		if (const UMetropiaGameplayAbility* MetropiaAbility = Cast<UMetropiaGameplayAbility>(AbilitySpec.Ability))
		{
			FGameplayTag InputTag = MetropiaAbility->StartupInputTag;

			// 입력 태그가 없으면 Ability 종류에 따라 기본 입력 태그를 지정한다
			if (!InputTag.IsValid() && AbilityClass->IsChildOf(UMetropiaMeleeAttack::StaticClass()))
			{
				InputTag = FGameplayTag::RequestGameplayTag(FName("InputTag.LMB"), false);
			}
			else if (!InputTag.IsValid() && AbilityClass->IsChildOf(UMetropiaRangedAttack::StaticClass()))
			{
				InputTag = FGameplayTag::RequestGameplayTag(FName("InputTag.RMB"), false);
			}

			if (InputTag.IsValid())
			{
				AbilitySpec.DynamicAbilityTags.AddTag(InputTag);
			}
			else
			{
				UE_LOG(LogGameplayTags, Error, TEXT("UMetropiaAbilitySystemComponent: InputTag is invalid for ability [%s]"), *GetNameSafe(AbilityClass));
			}
		}

		GiveAbility(AbilitySpec);
	}

	bStartupAbilitiesGiven = true;
}

void UMetropiaAbilitySystemComponent::InputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("InputTag Not Valid"));
		return;
	}

	if (HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling))
	{
		return;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);
	for (FGameplayAbilitySpec& abilitySpec : GetActivatableAbilities())
	{
		if (abilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			AbilitySpecInputPressed(abilitySpec);
			if (!abilitySpec.IsActive())
			{
				TryActivateAbility(abilitySpec.Handle);
			}
			else
			{
				if (!IsOwnerActorAuthoritative() && IsMeleeAbilitySpec(abilitySpec))
				{
					if (const UMetropiaMeleeAttack* MeleeAbility = Cast<UMetropiaMeleeAttack>(abilitySpec.GetPrimaryInstance()))
					{
						if (MeleeAbility->CanBufferComboInput())
						{
							ServerNotifyMeleeComboInput(abilitySpec.Handle);
						}
					}
				}

				InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, abilitySpec.Handle, abilitySpec.ActivationInfo.GetActivationPredictionKey());
			}
		}
	}
}

void UMetropiaAbilitySystemComponent::InputTagHeld(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;
	if (HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling)) return;
	FScopedAbilityListLock ActiveScopeLoc(*this);
	for (FGameplayAbilitySpec& abilitySpec : GetActivatableAbilities())
	{
		if (abilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			// 근접 콤보는 클릭 기반이므로 Held 입력으로 처리하지 않는다.
			if (IsMeleeAbilitySpec(abilitySpec))
			{
				continue;
			}

			AbilitySpecInputPressed(abilitySpec);
			if (!abilitySpec.IsActive())
			{
				TryActivateAbility(abilitySpec.Handle);
			}
		}
	}
}

void UMetropiaAbilitySystemComponent::InputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;

	FScopedAbilityListLock ActiveScopeLoc(*this);
	for (FGameplayAbilitySpec& abilitySpec : GetActivatableAbilities())
	{
		if (abilitySpec.DynamicAbilityTags.HasTagExact(InputTag) && abilitySpec.IsActive())
		{
			AbilitySpecInputReleased(abilitySpec);
			InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, abilitySpec.Handle, abilitySpec.ActivationInfo.GetActivationPredictionKey());
		}
	}
}

bool UMetropiaAbilitySystemComponent::IsMeleeAbilitySpec(const FGameplayAbilitySpec& AbilitySpec) const
{
	return AbilitySpec.Ability && AbilitySpec.Ability->GetClass()->IsChildOf(UMetropiaMeleeAttack::StaticClass());
}

bool UMetropiaAbilitySystemComponent::ConsumePendingMeleeComboInput(const FGameplayAbilitySpecHandle& AbilityHandle)
{
	if (PendingMeleeComboInputHandle != AbilityHandle)
	{
		return false;
	}

	PendingMeleeComboInputHandle = FGameplayAbilitySpecHandle();
	return true;
}

void UMetropiaAbilitySystemComponent::ClearPendingMeleeComboInput(const FGameplayAbilitySpecHandle& AbilityHandle)
{
	if (PendingMeleeComboInputHandle == AbilityHandle)
	{
		PendingMeleeComboInputHandle = FGameplayAbilitySpecHandle();
	}
}

void UMetropiaAbilitySystemComponent::ServerNotifyMeleeComboInput_Implementation(FGameplayAbilitySpecHandle AbilityHandle)
{
	if (!AbilityHandle.IsValid())
	{
		return;
	}

	FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(AbilityHandle);
	if (!AbilitySpec || !IsMeleeAbilitySpec(*AbilitySpec))
	{
		return;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);
	if (!AbilitySpec->IsActive())
	{
		PendingMeleeComboInputHandle = AbilityHandle;
		return;
	}

	if (UMetropiaMeleeAttack* MeleeAbility = Cast<UMetropiaMeleeAttack>(AbilitySpec->GetPrimaryInstance()))
	{
		MeleeAbility->HandleComboInput();
		return;
	}

	// 인스턴스가 아직 없으면 콤보 입력을 대기 상태로 저장한다.
	PendingMeleeComboInputHandle = AbilityHandle;
}
