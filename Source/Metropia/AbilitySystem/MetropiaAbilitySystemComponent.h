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

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "MetropiaAbilitySystemComponent.generated.h"

struct FGameplayTag;
class UGameplayAbility;

UCLASS()
class METROPIA_API UMetropiaAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	virtual void InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void AddCharacterAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupAbilities);
	bool TryActivateAbilityByTag(const FGameplayTag& AbilityTag);
	void TryCancelAbilityByInputTag(const FGameplayTag& AbilityTag);
	
	bool FindActivatableAbilityHandleByInputTag(const FGameplayTag& InputTag, FGameplayAbilitySpecHandle& OutHandle);

	// 지정 클래스의 어빌리티가 부여돼 있으면, 그 어빌리티의 StartupInputTag로 InputTagPressed를 호출한다.
	// 키를 직접 누른 것과 완전히 같은 경로를 타므로 활성/차단/취소 정책이 자동으로 일치한다.
	// 반환값은 호출 결과로 그 어빌리티가 실제 활성화됐는지 여부다. ( 260909 : KAN-612 )
	bool TryActivateAbilityAsInputPressed(const TSubclassOf<UGameplayAbility>& AbilityClass);
	void InputTagPressed(const FGameplayTag& InputTag);
	void InputTagHeld(const FGameplayTag& InputTag);
	void InputTagReleased(const FGameplayTag& InputTag);
	bool ConsumePendingMeleeComboInput(const FGameplayAbilitySpecHandle& AbilityHandle);
	void ClearPendingMeleeComboInput(const FGameplayAbilitySpecHandle& AbilityHandle);

	bool bStartupAbilitiesGiven = false;

protected:
	// The GE's granted tag owns one replicated cue across overlapping Slow effects.
	void UpdateSlowGameplayCue(FGameplayTag Tag, int32 Count);
	FDelegateHandle SlowTagDelegateHandle;
	bool bSlowGameplayCueActive = false;

	bool IsMeleeAbilitySpec(const FGameplayAbilitySpec& AbilitySpec) const;
	static FGameplayAbilitySpec* SelectBestInputAbilitySpec(TArray<FGameplayAbilitySpec*>& AbilitySpecs);
	static int32 GetInputActivationPriority(const FGameplayAbilitySpec& AbilitySpec);
	static const FGameplayAbilityActivationInfo& GetInputEventActivationInfo(const FGameplayAbilitySpec& AbilitySpec);
	FGameplayAbilitySpec* FindActiveInputAbilitySpec(const FGameplayTag& InputTag, bool bSkipMeleeAbilities);
	FGameplayAbilitySpec* FindActivatableInputAbilitySpec(const FGameplayTag& InputTag, bool bSkipMeleeAbilities);
	bool CanActivateInputAbilitySpec(const FGameplayAbilitySpec& AbilitySpec) const;
	void HandleInputPressedForSpec(FGameplayAbilitySpec& AbilitySpec);

	UFUNCTION(Server, Reliable)
	void ServerNotifyMeleeComboInput(FGameplayAbilitySpecHandle AbilityHandle);

	FGameplayAbilitySpecHandle PendingMeleeComboInputHandle;
};
