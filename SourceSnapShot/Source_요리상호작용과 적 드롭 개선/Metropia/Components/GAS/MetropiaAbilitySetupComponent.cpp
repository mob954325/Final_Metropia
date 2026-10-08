#include "MetropiaAbilitySetupComponent.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/Ability/MetropiaMeleeAttack.h"

UMetropiaAbilitySetupComponent::UMetropiaAbilitySetupComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

/**
 * @brief : ASC와 캐릭터의 Owner / Avatar 관계를 연결합니다
 * @details :
 *			- OwnerActor는 Ability를 소유하는 액터입니다
 *			- AvatarActor는 실제 월드에서 Ability를 실행하는 액터입니다
 *			- 지금 구조에서는 Character가 둘 다 맡습니다
 */
void UMetropiaAbilitySetupComponent::InitializeAbilityActorInfo(UAbilitySystemComponent* AbilitySystemComponent, AActor* OwnerActor, AActor* AvatarActor) const
{
	if (!AbilitySystemComponent || !OwnerActor || !AvatarActor)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(OwnerActor, AvatarActor);
}

/**
 * @brief : 시작 Ability들을 ASC에 등록합니다
 * @details :
 *			- 서버에서만 Ability를 부여합니다
 *			- 실제 입력 연결은 ASC 쪽 AddCharacterAbilities에서 태그 기준으로 처리합니다
 *			- 서버에서만 실행되어야 하며, 목록이 비어 있으면 기본 근접 공격을 하나 넣어줍니다
 */
void UMetropiaAbilitySetupComponent::GrantStartupAbilities(UMetropiaAbilitySystemComponent* AbilitySystemComponent) const
{
	if (!AbilitySystemComponent || !HasAuthority())
	{
		return;
	}

	AbilitySystemComponent->AddCharacterAbilities(ResolveStartupAbilities());
}

/**
 * @brief : 캐릭터 기본 Attribute 값을 세팅합니다
 * @details :
 *			- InitVitalsEffectClass가 비어 있으면 아무것도 하지 않습니다
 *			- GE를 자기 자신에게 적용해서 Health / Mana 같은 초기 값을 만듭니다
 *			- 지정된 GameplayEffect를 자기 자신에게 적용해서 초기 수치를 만듭니다
 */
void UMetropiaAbilitySetupComponent::InitializeDefaultAttributes(UAbilitySystemComponent* AbilitySystemComponent, UObject* SourceObject) const
{
	if (!AbilitySystemComponent || !SourceObject || !HasAuthority())
	{
		return;
	}

	if (!InitVitalsEffectClass)
	{
		return;
	}

	FGameplayEffectContextHandle ContextHandle = AbilitySystemComponent->MakeEffectContext();
	ContextHandle.AddSourceObject(SourceObject);

	const FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(InitVitalsEffectClass, 1.f, ContextHandle);
	if (SpecHandle.IsValid())
	{
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}

/**
 * @brief : 캐릭터용 GAS 초기화를 한 번에 처리합니다
 * @details :
 *			- ActorInfo는 서버와 클라이언트 모두 필요해서 먼저 설정합니다
 *			- Ability 부여와 Attribute 초기화는 서버에서만 진행합니다
 *			- ActorInfo 설정, 시작 Ability 부여, 기본 Attribute 적용을 순서대로 실행합니다
 */
void UMetropiaAbilitySetupComponent::InitializeCharacterAbilities(UMetropiaAbilitySystemComponent* AbilitySystemComponent, AActor* OwnerActor, AActor* AvatarActor) const
{
	InitializeAbilityActorInfo(AbilitySystemComponent, OwnerActor, AvatarActor);

	if (!HasAuthority())
	{
		return;
	}

	GrantStartupAbilities(AbilitySystemComponent);
	InitializeDefaultAttributes(AbilitySystemComponent, AvatarActor);
}

/**
 * @brief : 시작 Ability 목록을 결정합니다
 * @details :
 *	아직 BP에 Ability를 넣지 않은 상태에서도 테스트할 수 있게 기본 근접 공격을 넣어줍니다
 */
TArray<TSubclassOf<UGameplayAbility>> UMetropiaAbilitySetupComponent::ResolveStartupAbilities() const
{
	TArray<TSubclassOf<UGameplayAbility>> AbilitiesToGrant = StartupAbilities;

	if (AbilitiesToGrant.Num() == 0)
	{
		AbilitiesToGrant.Add(UMetropiaMeleeAttack::StaticClass());
	}

	return AbilitiesToGrant;
}

/**
 * @brief : Owner Actor의 서버 권한 여부를 확인합니다
 * @details : 컴포넌트는 직접 HasAuthority를 가지지 않으므로 Owner에게 물어봅니다
 */
bool UMetropiaAbilitySetupComponent::HasAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}
