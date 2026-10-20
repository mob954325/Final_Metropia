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
#include "Metropia/AbilitySystem/Ability/MetropiaReloadAbility.h"
#include "Metropia/Input/MetropiaSkillInputSettings.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

void UMetropiaAbilitySystemComponent::InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor)
{
	Super::InitAbilityActorInfo(InOwnerActor, InAvatarActor);
	if (IsOwnerActorAuthoritative())
	{
		const FGameplayTag SlowTag = FGameplayTag::RequestGameplayTag(TEXT("State.Debuff.Slow"));
		if (!SlowTagDelegateHandle.IsValid())
		{
			SlowTagDelegateHandle = RegisterGameplayTagEvent(SlowTag, EGameplayTagEventType::NewOrRemoved)
				.AddUObject(this, &UMetropiaAbilitySystemComponent::UpdateSlowGameplayCue);
		}
		UpdateSlowGameplayCue(SlowTag, GetTagCount(SlowTag));
	}
}

void UMetropiaAbilitySystemComponent::UpdateSlowGameplayCue(FGameplayTag Tag, int32 Count)
{
	if (!IsOwnerActorAuthoritative() || bSlowGameplayCueActive == (Count > 0)) return;
	bSlowGameplayCueActive = Count > 0;
	const FGameplayTag CueTag = FGameplayTag::RequestGameplayTag(TEXT("GameplayCue.Debuff.Slow"));
	// AddGameplayCue maintains one replicated entry, including for late-joining clients.
	// GE GameplayCues under Mixed replication would remove every matching entry when
	// just one of several independent GEs ends, so route this cue via the granted tag.
	if (bSlowGameplayCueActive) AddGameplayCue(CueTag, MakeEffectContext());
	else RemoveGameplayCue(CueTag);
}

void UMetropiaAbilitySystemComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SlowTagDelegateHandle.IsValid())
	{
		UnregisterGameplayTagEvent(SlowTagDelegateHandle,
			FGameplayTag::RequestGameplayTag(TEXT("State.Debuff.Slow")), EGameplayTagEventType::NewOrRemoved);
		SlowTagDelegateHandle.Reset();
	}
	UpdateSlowGameplayCue(FGameplayTag(), 0);
	Super::EndPlay(EndPlayReason);
}

namespace MetropiaGASDebug
{
	static FString BoolString(const bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	static FString TagString(const FGameplayTag& Tag)
	{
		return Tag.IsValid() ? Tag.ToString() : TEXT("<invalid>");
	}

	static FString TagsString(const FGameplayTagContainer& Tags)
	{
		const FString Result = Tags.ToStringSimple();
		return Result.IsEmpty() ? TEXT("<none>") : Result;
	}

	static FString AbilitySpecString(const FGameplayAbilitySpec& AbilitySpec)
	{
		const UMetropiaGameplayAbility* MetropiaAbility = Cast<UMetropiaGameplayAbility>(AbilitySpec.Ability);
		const int32 Priority = MetropiaAbility ? MetropiaAbility->InputActivationPriority : 0;
		return FString::Printf(
			TEXT("ability=%s class=%s active=%s priority=%d tags=%s"),
			*GetNameSafe(AbilitySpec.Ability),
			*GetNameSafe(AbilitySpec.Ability ? AbilitySpec.Ability->GetClass() : nullptr),
			*BoolString(AbilitySpec.IsActive()),
			Priority,
			*TagsString(AbilitySpec.DynamicAbilityTags));
	}
}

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
			//if (!InputTag.IsValid() && AbilityClass->IsChildOf(UMetropiaMeleeAttack::StaticClass()))
			//{
			//	InputTag = FGameplayTag::RequestGameplayTag(FName("InputTag.LMB"), false);
			//}

			if (InputTag.IsValid())
			{
				AbilitySpec.DynamicAbilityTags.AddTag(InputTag);
			}
			else
			{
				UE_LOG(LogGameplayTags, Error, TEXT("UMetropiaAbilitySystemComponent: InputTag is invalid for ability [%s]"), *GetNameSafe(AbilityClass));
			}

			// UE_LOG(
				// LogGameplayTags,
				// Warning,
				// TEXT("[MetropiaGAS][GrantAbility] class=%s startupInput=%s priority=%d dynamicTags=%s"),
				// *GetNameSafe(AbilityClass),
				// *MetropiaGASDebug::TagString(InputTag),
				// MetropiaAbility->InputActivationPriority,
				// *MetropiaGASDebug::TagsString(AbilitySpec.DynamicAbilityTags));
		}

		GiveAbility(AbilitySpec);
	}

	bStartupAbilitiesGiven = true;
}

bool UMetropiaAbilitySystemComponent::TryActivateAbilityByTag(const FGameplayTag& AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ActivateByTag] AbilityTag Not Valid"));
		return false;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);
	FGameplayAbilitySpec* AbilitySpec = FindActivatableInputAbilitySpec(AbilityTag, false);
	if (!AbilitySpec)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ActivateByTag] no activatable ability selected for tag=%s"), *AbilityTag.ToString());
		return false;
	}

	const bool bActivated = TryActivateAbility(AbilitySpec->Handle);
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ActivateByTag] TryActivateAbility result=%s spec=%s"), *MetropiaGASDebug::BoolString(bActivated), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
	return bActivated;
}

void UMetropiaAbilitySystemComponent::TryCancelAbilityByInputTag(const FGameplayTag& AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return;
	}

	FScopedAbilityListLock AbilityListLock(*this);
	FGameplayAbilitySpec* AbilitySpec = FindActiveInputAbilitySpec(AbilityTag, false);
	if (!AbilitySpec)
	{
		return;
	}

	CancelAbilityHandle(AbilitySpec->Handle);	
}

/**
 * @brief 입력 태그로 활성화 가능한 Ability를 찾아 그 SpecHandle을 반환한다.
 * @details TryActivateAbilityByTag와 동일한 선택 로직(FindActivatableInputAbilitySpec)을
 *			사용하므로, 여기서 반환한 핸들은 TryActivateAbility로 활성화되는 스펙과 반드시 일치한다.
 *			(우선순위 선택 SelectBestInputAbilitySpec, 활성화 가능 필터, 리스트 락 포함)
 * @param InputTag 찾을 입력 태그 (Ability의 StartupInputTag = Spec.DynamicAbilityTags)
 * @param OutHandle 성공 시 선택된 Ability Spec의 핸들
 * @return 활성화 가능한 스펙을 찾고 핸들이 유효하면 true
 */
bool UMetropiaAbilitySystemComponent::FindActivatableAbilityHandleByInputTag(const FGameplayTag& InputTag, FGameplayAbilitySpecHandle& OutHandle)
{
	OutHandle = FGameplayAbilitySpecHandle();

	if (!InputTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindHandleByInput] InputTag Not Valid"));
		return false;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);
	FGameplayAbilitySpec* AbilitySpec = FindActivatableInputAbilitySpec(InputTag, false);
	if (!AbilitySpec)
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindHandleByInput] no activatable ability selected for tag=%s"), *InputTag.ToString());
		return false;
	}

	OutHandle = AbilitySpec->Handle;
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindHandleByInput] selected spec=%s"), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
	return OutHandle.IsValid();
}

/**
 * @brief 어빌리티 클래스로 그 어빌리티의 입력 태그를 찾아 키 입력과 동일한 경로로 활성화를 요청한다.
 * @details 자동 재장전(KAN-612)처럼 "그 키를 누른 것과 똑같이" 동작해야 하는 경우에 쓴다.
 *			TryActivateAbilityByTag가 아니라 InputTagPressed를 태우는 이유는, 입력 경로에만
 *			있는 정책(State.Rolling 중 무시, 활성 스펙 우선 선택, 우선순위 비교)까지 그대로
 *			따라가야 수동 입력과 거동이 갈리지 않기 때문이다.
 */
bool UMetropiaAbilitySystemComponent::TryActivateAbilityAsInputPressed(const TSubclassOf<UGameplayAbility>& AbilityClass)
{
	if (!AbilityClass)
	{
		return false;
	}

	FGameplayTag InputTag;
	{
		FScopedAbilityListLock ActiveScopeLock(*this);
		for (const FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
		{
			if (!AbilitySpec.Ability || !AbilitySpec.Ability->IsA(AbilityClass))
			{
				continue;
			}

			if (const UMetropiaGameplayAbility* MetropiaAbility = Cast<UMetropiaGameplayAbility>(AbilitySpec.Ability))
			{
				InputTag = MetropiaAbility->StartupInputTag;
			}
			break;
		}
	}

	if (!InputTag.IsValid())
	{
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][InputPressedByClass] no StartupInputTag for class=%s"),
			// *GetNameSafe(AbilityClass.Get()));
		return false;
	}

	InputTagPressed(InputTag);

	bool bActivated = false;
	{
		FScopedAbilityListLock ActiveScopeLock(*this);
		for (const FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
		{
			if (AbilitySpec.Ability && AbilitySpec.Ability->IsA(AbilityClass) && AbilitySpec.IsActive())
			{
				bActivated = true;
				break;
			}
		}
	}

	// 실제 키는 누르면 반드시 떼진다. release를 보내지 않으면 그 스펙의 InputPressed가
	// 계속 true로 남아, 누르고 있지도 않은 키가 눌린 상태로 취급된다. 이 경로는 키를
	// 한 번 탭한 것과 같아야 하므로 press 직후 release까지 보낸다.
	// InputTagReleased는 활성 스펙에 InputReleased 이벤트만 보내고 어빌리티를 취소하지 않는다.
	InputTagReleased(InputTag);

	if (!bActivated)
	{
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][InputPressedByClass] class=%s did not become active (inputTag=%s)"),
			// *GetNameSafe(AbilityClass.Get()),
			// *InputTag.ToString());
	}

	return bActivated;
}

void UMetropiaAbilitySystemComponent::InputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] InputTag Not Valid"));
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][InputPressed] tag=%s owner=%s avatar=%s authoritative=%s abilityCount=%d rolling=%s"),
		// *InputTag.ToString(),
		// *GetNameSafe(AbilityActorInfo.IsValid() ? AbilityActorInfo->OwnerActor.Get() : nullptr),
		// *GetNameSafe(AbilityActorInfo.IsValid() ? AbilityActorInfo->AvatarActor.Get() : nullptr),
		// *MetropiaGASDebug::BoolString(IsOwnerActorAuthoritative()),
		// GetActivatableAbilities().Num(),
		// *MetropiaGASDebug::BoolString(HasMatchingGameplayTag(GameplayTags.State_Rolling)));

	if (HasMatchingGameplayTag(GameplayTags.State_Rolling))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] ignored because State.Rolling is active"));
		return;
	}

	// 2/3번 스킬 키는 프로젝트 세팅에서 막아 둘 수 있다. ( KAN-865 )
	if (UMetropiaSkillInputSettings::IsInputTagBlocked(InputTag))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] ignored because %s is disabled in Metropia Skill Input Settings"), *InputTag.ToString());
		return;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);

	if (FGameplayAbilitySpec* ActiveAbilitySpec = FindActiveInputAbilitySpec(InputTag, false))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] active spec selected: %s"), *MetropiaGASDebug::AbilitySpecString(*ActiveAbilitySpec));
		HandleInputPressedForSpec(*ActiveAbilitySpec);
		return;
	}

	if (FGameplayAbilitySpec* ActivatableAbilitySpec = FindActivatableInputAbilitySpec(InputTag, false))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] activatable spec selected: %s"), *MetropiaGASDebug::AbilitySpecString(*ActivatableAbilitySpec));
		HandleInputPressedForSpec(*ActivatableAbilitySpec);
		return;
	}

	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputPressed] no ability selected for tag=%s"), *InputTag.ToString());
}

void UMetropiaAbilitySystemComponent::InputTagHeld(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputHeld] InputTag Not Valid"));
		return;
	}

	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][InputHeld] tag=%s owner=%s avatar=%s authoritative=%s abilityCount=%d rolling=%s"),
		// *InputTag.ToString(),
		// *GetNameSafe(AbilityActorInfo.IsValid() ? AbilityActorInfo->OwnerActor.Get() : nullptr),
		// *GetNameSafe(AbilityActorInfo.IsValid() ? AbilityActorInfo->AvatarActor.Get() : nullptr),
		// *MetropiaGASDebug::BoolString(IsOwnerActorAuthoritative()),
		// GetActivatableAbilities().Num(),
		// *MetropiaGASDebug::BoolString(HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling)));

	if (HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Rolling))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputHeld] ignored because State.Rolling is active"));
		return;
	}

	// 누르고 있는 동안에도 어빌리티가 켜지므로 Pressed와 같은 곳에서 막는다. ( KAN-865 )
	if (UMetropiaSkillInputSettings::IsInputTagBlocked(InputTag))
	{
		return;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);

	FGameplayAbilitySpec* AbilitySpec = FindActiveInputAbilitySpec(InputTag, true);
	if (!AbilitySpec)
	{
		AbilitySpec = FindActivatableInputAbilitySpec(InputTag, true);
	}

	if (!AbilitySpec)
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputHeld] no ability selected for tag=%s"), *InputTag.ToString());
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputHeld] spec selected: %s"), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
	AbilitySpecInputPressed(*AbilitySpec);
	if (!AbilitySpec->IsActive())
	{
		const bool bActivated = TryActivateAbility(AbilitySpec->Handle);
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputHeld] TryActivateAbility result=%s spec=%s"), *MetropiaGASDebug::BoolString(bActivated), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
	}
}

void UMetropiaAbilitySystemComponent::InputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputReleased] InputTag Not Valid"));
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputReleased] tag=%s"), *InputTag.ToString());

	FScopedAbilityListLock ActiveScopeLoc(*this);
	for (FGameplayAbilitySpec& abilitySpec : GetActivatableAbilities())
	{
		if (abilitySpec.DynamicAbilityTags.HasTagExact(InputTag) && abilitySpec.IsActive())
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][InputReleased] releasing spec: %s"), *MetropiaGASDebug::AbilitySpecString(abilitySpec));
			AbilitySpecInputReleased(abilitySpec);
			InvokeReplicatedEvent(
				EAbilityGenericReplicatedEvent::InputReleased,
				abilitySpec.Handle,
				GetInputEventActivationInfo(abilitySpec).GetActivationPredictionKey());
		}
	}
}

bool UMetropiaAbilitySystemComponent::IsMeleeAbilitySpec(const FGameplayAbilitySpec& AbilitySpec) const
{
	return AbilitySpec.Ability && AbilitySpec.Ability->GetClass()->IsChildOf(UMetropiaMeleeAttack::StaticClass());
}

FGameplayAbilitySpec* UMetropiaAbilitySystemComponent::SelectBestInputAbilitySpec(TArray<FGameplayAbilitySpec*>& AbilitySpecs)
{
	FGameplayAbilitySpec* BestAbilitySpec = nullptr;
	int32 BestPriority = MIN_int32;

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][SelectBest] candidateCount=%d"), AbilitySpecs.Num());
	for (FGameplayAbilitySpec* AbilitySpec : AbilitySpecs)
	{
		if (!AbilitySpec || !AbilitySpec->Ability)
		{
			UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][SelectBest] skipped null candidate"));
			continue;
		}

		const int32 Priority = GetInputActivationPriority(*AbilitySpec);
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][SelectBest] candidate priority=%d %s"), Priority, *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
		if (!BestAbilitySpec || Priority > BestPriority)
		{
			BestAbilitySpec = AbilitySpec;
			BestPriority = Priority;
		}
	}

	if (BestAbilitySpec)
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][SelectBest] selected priority=%d %s"), BestPriority, *MetropiaGASDebug::AbilitySpecString(*BestAbilitySpec));
	}
	else
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][SelectBest] selected none"));
	}

	return BestAbilitySpec;
}

int32 UMetropiaAbilitySystemComponent::GetInputActivationPriority(const FGameplayAbilitySpec& AbilitySpec)
{
	const UMetropiaGameplayAbility* MetropiaAbility = Cast<UMetropiaGameplayAbility>(AbilitySpec.Ability);
	return MetropiaAbility ? MetropiaAbility->InputActivationPriority : 0;
}

const FGameplayAbilityActivationInfo& UMetropiaAbilitySystemComponent::GetInputEventActivationInfo(const FGameplayAbilitySpec& AbilitySpec)
{
	const TArray<UGameplayAbility*> Instances = AbilitySpec.GetAbilityInstances();
	if (!Instances.IsEmpty())
	{
		return Instances.Last()->GetCurrentActivationInfoRef();
	}

PRAGMA_DISABLE_DEPRECATION_WARNINGS
	return AbilitySpec.ActivationInfo;
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

FGameplayAbilitySpec* UMetropiaAbilitySystemComponent::FindActiveInputAbilitySpec(const FGameplayTag& InputTag, const bool bSkipMeleeAbilities)
{
	TArray<FGameplayAbilitySpec*> Candidates;

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActive] tag=%s skipMelee=%s"), *InputTag.ToString(), *MetropiaGASDebug::BoolString(bSkipMeleeAbilities));
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		const bool bMatchesInput = AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag);
		const bool bActive = AbilitySpec.IsActive();
		const bool bMelee = IsMeleeAbilitySpec(AbilitySpec);
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][FindActive] inspect matches=%s active=%s melee=%s %s"),
			// *MetropiaGASDebug::BoolString(bMatchesInput),
			// *MetropiaGASDebug::BoolString(bActive),
			// *MetropiaGASDebug::BoolString(bMelee),
			// *MetropiaGASDebug::AbilitySpecString(AbilitySpec));

		if (!bMatchesInput || !bActive)
		{
			continue;
		}

		if (bSkipMeleeAbilities && bMelee)
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActive] skip melee spec: %s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
			continue;
		}

		Candidates.Add(&AbilitySpec);
	}

	return SelectBestInputAbilitySpec(Candidates);
}

FGameplayAbilitySpec* UMetropiaAbilitySystemComponent::FindActivatableInputAbilitySpec(const FGameplayTag& InputTag, const bool bSkipMeleeAbilities)
{
	TArray<FGameplayAbilitySpec*> Candidates;

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActivatable] tag=%s skipMelee=%s"), *InputTag.ToString(), *MetropiaGASDebug::BoolString(bSkipMeleeAbilities));
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		const bool bMatchesInput = AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag);
		const bool bActive = AbilitySpec.IsActive();
		const bool bMelee = IsMeleeAbilitySpec(AbilitySpec);
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][FindActivatable] inspect matches=%s active=%s melee=%s %s"),
			// *MetropiaGASDebug::BoolString(bMatchesInput),
			// *MetropiaGASDebug::BoolString(bActive),
			// *MetropiaGASDebug::BoolString(bMelee),
			// *MetropiaGASDebug::AbilitySpecString(AbilitySpec));

		if (!bMatchesInput || bActive)
		{
			continue;
		}

		if (bSkipMeleeAbilities && bMelee)
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActivatable] skip melee spec: %s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
			continue;
		}

		if (!CanActivateInputAbilitySpec(AbilitySpec))
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActivatable] CanActivate=false spec=%s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
			continue;
		}

		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][FindActivatable] candidate accepted: %s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
		Candidates.Add(&AbilitySpec);
	}

	return SelectBestInputAbilitySpec(Candidates);
}

bool UMetropiaAbilitySystemComponent::CanActivateInputAbilitySpec(const FGameplayAbilitySpec& AbilitySpec) const
{
	if (!AbilitySpec.Ability || !AbilityActorInfo.IsValid())
	{
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][CanActivateSpec] invalid abilityOrActorInfo ability=%s actorInfoValid=%s"),
			// *GetNameSafe(AbilitySpec.Ability),
			// *MetropiaGASDebug::BoolString(AbilityActorInfo.IsValid()));
		return false;
	}

	FGameplayTagContainer OptionalRelevantTags;
	const bool bCanActivate = AbilitySpec.Ability->CanActivateAbility(
		AbilitySpec.Handle,
		AbilityActorInfo.Get(),
		nullptr,
		nullptr,
		&OptionalRelevantTags);

	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][CanActivateSpec] result=%s relevantTags=%s %s"),
		// *MetropiaGASDebug::BoolString(bCanActivate),
		// *MetropiaGASDebug::TagsString(OptionalRelevantTags),
		// *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
	return bCanActivate;
}

void UMetropiaAbilitySystemComponent::HandleInputPressedForSpec(FGameplayAbilitySpec& AbilitySpec)
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][HandlePressed] begin %s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
	AbilitySpecInputPressed(AbilitySpec);

	if (!AbilitySpec.IsActive())
	{
		const bool bActivated = TryActivateAbility(AbilitySpec.Handle);
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][HandlePressed] TryActivateAbility result=%s spec=%s"), *MetropiaGASDebug::BoolString(bActivated), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
		return;
	}

	if (!IsOwnerActorAuthoritative() && IsMeleeAbilitySpec(AbilitySpec))
	{
		if (const UMetropiaMeleeAttack* MeleeAbility = Cast<UMetropiaMeleeAttack>(AbilitySpec.GetPrimaryInstance()))
		{
			if (MeleeAbility->CanBufferComboInput())
			{
				// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][HandlePressed] notify server melee combo input spec=%s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
				ServerNotifyMeleeComboInput(AbilitySpec.Handle);
			}
		}
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][HandlePressed] invoke replicated InputPressed event spec=%s"), *MetropiaGASDebug::AbilitySpecString(AbilitySpec));
	InvokeReplicatedEvent(
		EAbilityGenericReplicatedEvent::InputPressed,
		AbilitySpec.Handle,
		GetInputEventActivationInfo(AbilitySpec).GetActivationPredictionKey());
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
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ServerMeleeCombo] invalid handle"));
		return;
	}

	FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(AbilityHandle);
	if (!AbilitySpec || !IsMeleeAbilitySpec(*AbilitySpec))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ServerMeleeCombo] spec missing or not melee"));
		return;
	}

	FScopedAbilityListLock ActiveScopeLoc(*this);
	if (!AbilitySpec->IsActive())
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ServerMeleeCombo] spec inactive, store pending input: %s"), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
		PendingMeleeComboInputHandle = AbilityHandle;
		return;
	}

	if (UMetropiaMeleeAttack* MeleeAbility = Cast<UMetropiaMeleeAttack>(AbilitySpec->GetPrimaryInstance()))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ServerMeleeCombo] handle combo input: %s"), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
		MeleeAbility->HandleComboInput();
		return;
	}

	// 인스턴스가 아직 없으면 콤보 입력을 대기 상태로 저장한다.
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][ServerMeleeCombo] primary instance missing, store pending input: %s"), *MetropiaGASDebug::AbilitySpecString(*AbilitySpec));
	PendingMeleeComboInputHandle = AbilityHandle;
}
