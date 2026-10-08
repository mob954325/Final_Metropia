/**
 * @class : GAS에서 숫자관련 속성들을 관리하는 UMetropiaAttributeSet 클래스
 * @authors : 이창진
 */

#include "MetropiaAttributeSet.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayEffectExtension.h"
#include "Metropia/Interaction/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

UMetropiaAttributeSet::UMetropiaAttributeSet()
{
	const FMetropiaGameplayTags GATags = FMetropiaGameplayTags::Get();

	// 태그 : FProperty 를 TMap에 추가해주자.
	TagToAttributes.Add(GATags.Attributes_MaxHealth, GetMaxHealthAttribute);
	TagToAttributes.Add(GATags.Attributes_MaxMana, GetMaxManaAttribute);
}

void UMetropiaAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 바이탈수치
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, Mana, COND_None, REPNOTIFY_Always);
}

void UMetropiaAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth() );
	}
	if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana() );
	}
}

void UMetropiaAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	UE_LOG(LogTemp, Warning, TEXT("PostGameplayEffectExecute: Attribute = %s"),
		*Data.EvaluatedData.Attribute.GetName());

	// Effect 실행 정보를 Props로 정리해서 데미지 처리에서 사용할 대상 정보를 가져옵니다
	FEffectProperties Props;
	SetEffectProperties(Data, Props);

	// 이미 죽은 대상에게 추가 데미지나 죽음 처리가 다시 들어가지 않도록 막습니다
	if (Props.TargetCharacter && Props.TargetCharacter->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Props.TargetCharacter)) return;

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		UE_LOG(LogTemp, Warning, TEXT("Health clamped: %f"), GetHealth());
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
	}
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		UE_LOG(LogTemp, Warning, TEXT("IncomingDamage received: %f"), GetIncomingDamage());
		HandleIncomingDamage(Props);
	}
}

/**
 *	@brief : GE_Damage가 IncomingDamage에 넣어준 값을 실제 Health에 반영합니다
 *	@details :
 *				1. IncomingDamage는 데미지 전달용 임시 Attribute라서 사용 후 0으로 초기화합니다
 *				2. Health가 0 이하가 되면 CombatInterface를 통해 대상 캐릭터의 Die()를 호출합니다
 *				3. AttributeSet은 캐릭터 구현을 직접 몰라도 인터페이스만 보고 죽음 처리를 요청할 수 있습니다
 */
void UMetropiaAttributeSet::HandleIncomingDamage(const FEffectProperties& Props)
{
	const float Damage = GetIncomingDamage();
	SetIncomingDamage(0.f);

	if (Damage <= 0.f)
	{
		return;
	}

	const float NewHealth = GetHealth() - Damage;
	SetHealth(FMath::Clamp(NewHealth, 0.f, GetMaxHealth()));

	if (NewHealth <= 0.f)
	{
		if (Props.TargetCharacter && Props.TargetCharacter->Implements<UMetropiaCombatInterface>())
		{
			UE_LOG(LogGameplayTags, Error, TEXT("죽었습니다....!!!!"));
			IMetropiaCombatInterface::Execute_Die(Props.TargetCharacter);
		}
	}
}

void UMetropiaAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}

	if (Attribute == GetMaxManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.f, GetMaxMana()));
	}
}

/**
 * @brief GameplayEffect의 Source와 Target 정보를 정리한다.
 * @details :
 * 		Source:
 * 			- GameplayEffect를 발생시킨 쪽
 * 			- 예: 공격자, 스킬 시전자
 * 			- EffectContext에서 Source AbilitySystemComponent를 가져온다.
 * 			- Source ASC, ActorInfo, AvatarActor가 유효하면 Source AvatarActor를 저장한다.
 * 			- Source PlayerController를 가져온다.
 * 			- PlayerController가 없고 SourceAvatarActor가 Pawn이면 Pawn에서 Controller를 직접 가져온다.
 *
 * 		Target:
 * 			- GameplayEffect를 적용받는 쪽
 * 			- 예: 피격자, 효과 적용 대상
 * 			- Target ActorInfo와 AvatarActor가 유효하면 Target AvatarActor를 저장한다.
 * 			- Target PlayerController를 가져온다.
 * 			- TargetAvatarActor를 ACharacter로 캐스팅한다.
 * 			- TargetAvatarActor에서 AbilitySystemComponent를 가져온다.
 */
void UMetropiaAttributeSet::SetEffectProperties( const FGameplayEffectModCallbackData& OutData, FEffectProperties& OutEffectProperties) const
{
	// GameplayEffect의 Context 정보를 가져온다.
	OutEffectProperties.EffectContextHandle = OutData.EffectSpec.GetContext();
	// Source의 AbilitySystemComponent를 가져온다.
	OutEffectProperties.SourceAbilitySystemComponent = OutEffectProperties.EffectContextHandle.GetOriginalInstigatorAbilitySystemComponent();

	// Source 정보가 유효하면 Source 관련 정보를 저장한다.
	if (IsValid(OutEffectProperties.SourceAbilitySystemComponent) &&
		OutEffectProperties.SourceAbilitySystemComponent->AbilityActorInfo.IsValid() &&
		OutEffectProperties.SourceAbilitySystemComponent->AbilityActorInfo->AvatarActor.IsValid())
	{
		OutEffectProperties.SourceAvatarActor = OutEffectProperties.SourceAbilitySystemComponent->AbilityActorInfo->AvatarActor.Get();

		OutEffectProperties.SourceController = OutEffectProperties.SourceAbilitySystemComponent->AbilityActorInfo->PlayerController.Get();

		// PlayerController가 없으면 Pawn에서 Controller를 가져온다.
		if (OutEffectProperties.SourceController == nullptr && OutEffectProperties.SourceAvatarActor != nullptr)
		{
			if (const APawn* Pawn = Cast<APawn>(OutEffectProperties.SourceAvatarActor))
			{
				OutEffectProperties.SourceController = Pawn->GetController();
			}
		}
	}

	// Target 정보가 유효하면 Target 관련 정보를 저장한다.
	if (OutData.Target.AbilityActorInfo.IsValid() && OutData.Target.AbilityActorInfo->AvatarActor.IsValid())
	{
		OutEffectProperties.TargetAvatarActor = OutData.Target.AbilityActorInfo->AvatarActor.Get();
		OutEffectProperties.TargetController = OutData.Target.AbilityActorInfo->PlayerController.Get();
		OutEffectProperties.TargetCharacter = Cast<ACharacter>(OutEffectProperties.TargetAvatarActor);

		OutEffectProperties.TargetAbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(
				OutEffectProperties.TargetAvatarActor
			);
	}
}

void UMetropiaAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth) const
{
	UE_LOG(LogTemp, Warning, TEXT("OnRep_Health called: %f -> %f"), OldHealth.GetCurrentValue(), GetHealth());
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, Health, OldHealth);
}

void UMetropiaAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, Mana, OldMana);
}

void UMetropiaAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, MaxHealth, OldMaxHealth);
}

void UMetropiaAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, MaxMana, OldMaxMana);
}


