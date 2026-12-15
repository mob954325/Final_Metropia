/*
 * [261112] 무적 치트에서도 피격 연출과 사운드를 유지하고 체력 감소와 사망 판정만 생략
 * @date 2026-11-12
 * [260929] 플레이어 최소 체력 제한 해제 및 체력 0 사망 처리 복구
 * @date 2026-09-29
 * @class : GAS에서 숫자관련 속성들을 관리하는 UMetropiaAttributeSet 클래스
 * @authors : 이창진
 */

#include "MetropiaAttributeSet.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayEffectExtension.h"
#include "Metropia/Metropia.h"
#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"
#include "Metropia/Actor/Item/MetropiaProjectile.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Components/Cheat/MetropiaCheatControllerComponent.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Battle/Damage/BattleDamageWidget.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "VisualLogger/VisualLogger.h"

namespace MetropiaAttributeSetSound
{
	static const FName EnemyDieSoundId(TEXT("SFX_Enemy_Die"));
	static const FName EnemyMeleeAttackedSoundId(TEXT("SFX_Enemy_Melee_Attacked"));
	static const FName EnemyRangedAttackedSoundId(TEXT("SFX_Enemy_Ranged_Attacked"));
	static const FName PlayerHitSoundId(TEXT("SFX_Player_Hit"));

	static bool IsEnemyTarget(const FEffectProperties& Props)
	{
		return IsValid(Props.TargetCharacter) && Props.TargetCharacter->IsA<AMetropiaEnemyCharacterBase>();
	}

	static bool IsPlayerSource(const FEffectProperties& Props)
	{
		if (IsValid(Props.SourceController) && Props.SourceController->IsPlayerController())
		{
			return true;
		}

		const APawn* SourcePawn = Cast<APawn>(Props.SourceAvatarActor);
		return IsValid(SourcePawn) && SourcePawn->IsPlayerControlled();
	}

	static void PlayEnemySFX(const FEffectProperties& Props, const FName SoundId)
	{
		if (!IsValid(Props.TargetAvatarActor) || Props.TargetAvatarActor->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}

		UMetropiaSoundFunctionLibrary::PlaySFX(
			Props.TargetAvatarActor,
			SoundId,
			FVector::ZeroVector);
	}

	// 적 사망음을 다시 재생하기까지의 최소 간격 (초). 광역기로 여러 마리가 한꺼번에 죽을 때 소리가 겹치지 않게 한다.
	static constexpr double EnemyDieSoundMinInterval = 0.12;

	// 마지막으로 적 사망음을 재생한 월드 시간. 한 번도 재생하지 않았으면 매우 작은 값이다.
	static double LastEnemyDieSoundTime = -DBL_MAX;

	static void PlayEnemyDieSFX(const FEffectProperties& Props)
	{
		if (!IsValid(Props.TargetAvatarActor))
		{
			return;
		}

		const UWorld* World = Props.TargetAvatarActor->GetWorld();
		if (!World)
		{
			return;
		}

		// PIE를 다시 시작하면 월드 시간이 0부터 시작하므로, 시간이 거꾸로 갔으면 이전 세션의 값을 버린다.
		const double Now = World->GetTimeSeconds();
		if (Now < LastEnemyDieSoundTime)
		{
			LastEnemyDieSoundTime = -DBL_MAX;
		}

		if (Now - LastEnemyDieSoundTime < EnemyDieSoundMinInterval)
		{
			return;
		}

		// 데디케이티드 서버에서는 PlayEnemySFX가 재생하지 않으므로 시각도 갱신하지 않는다.
		if (Props.TargetAvatarActor->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}

		LastEnemyDieSoundTime = Now;
		PlayEnemySFX(Props, EnemyDieSoundId);
	}

	static void PlayPlayerHitSFX(const FEffectProperties& Props)
	{
		AController* TargetController = Props.TargetController;
		if (!IsValid(TargetController))
		{
			if (const APawn* TargetPawn = Cast<APawn>(Props.TargetAvatarActor))
			{
				TargetController = TargetPawn->GetController();
			}
		}

		if (AMetropiaPlayerController* TargetPlayerController = Cast<AMetropiaPlayerController>(TargetController))
		{
			TargetPlayerController->ClientPlaySFX(PlayerHitSoundId);
		}
	}
}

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
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMetropiaAttributeSet, MoveSpeedMultiplier, COND_None, REPNOTIFY_Always); // 이동속도 조절 추가 (260922 : 이성호)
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
	if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
}

void UMetropiaAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// Effect 실행 정보를 Props로 정리해서 데미지 처리에서 사용할 대상 정보를 가져옵니다
	FEffectProperties Props;
	SetEffectProperties(Data, Props);

	UE_VLOG_UELOG(Props.TargetAvatarActor, LogMetropiaCombat, Log, TEXT("PostGameplayEffectExecute: Attribute = %s"),
		*Data.EvaluatedData.Attribute.GetName());

	// 이미 죽은 대상에게 추가 데미지나 죽음 처리가 다시 들어가지 않도록 막습니다
	if (Props.TargetCharacter && Props.TargetCharacter->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Props.TargetCharacter)) return;

	// 저스트 회피로 흘린 바로 그 공격자의 피해는 무시한다. ( KAN-724 )
	//
	// 시간 기반 무적과 따로 두는 이유가 있다. 적을 쏘면 히트스톱이 그 적을 늦춰 타격 시점이
	// 뒤로 밀리는데, 무적 타이머는 게임 시간으로 돌아 먼저 만료될 수 있다. 그러면 분명히
	// 저스트가 떴는데 맞는다. 공격자를 기억해 두면 타이밍과 무관하게 막힌다.
	//
	// 여기에 두면 근접·돌진·투사체가 전부 이 한 곳을 지나므로 경로마다 가드를 달 필요가 없다.
	// IncomingDamage를 비우고 나가는 이유는 무적 분기와 같다. 아래 주석을 참고할 것.
	if (IsValid(Props.TargetAvatarActor) && IsValid(Props.SourceAvatarActor))
	{
		if (const UMetropiaJustDodgeComponent* JustDodge =
			Props.TargetAvatarActor->FindComponentByClass<UMetropiaJustDodgeComponent>())
		{
			if (JustDodge->IsDodgingAttacker(Props.SourceAvatarActor))
			{
				if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
				{
					SetIncomingDamage(0.f);
				}
				return;
			}
		}
	}

	// 위장 중인 미믹상자처럼 무적 상태인 대상은 모든 속성 변경(데미지 포함)을 무시합니다
	if (Props.TargetCharacter && Props.TargetCharacter->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsInvulnerable(Props.TargetCharacter))
	{
		// 무시하더라도 IncomingDamage만은 반드시 비우고 나간다.
		//
		// 이 훅은 사후 훅이라 값은 이미 써진 상태다. 그런데 이 속성을 0으로 되돌리는 곳이
		// HandleIncomingDamage 하나뿐인데, 여기서 일찍 반환하면 그게 돌지 않는다.
		// 데미지 모디파이어가 Additive라 남은 값이 다음 피격에 그대로 더해진다.
		// 즉 비우지 않으면 무적이 데미지를 취소하는 게 아니라 미루는 것이 된다. ( KAN-724 )
		if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
		{
			SetIncomingDamage(0.f);
		}
		return;
	}

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
		UE_VLOG_UELOG(Props.TargetAvatarActor, LogMetropiaCombat, Verbose, TEXT("Health clamped: %f"), GetHealth());
	}
	if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
	}
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		UE_VLOG_UELOG(Props.TargetAvatarActor, LogMetropiaCombat, Log, TEXT("IncomingDamage received: %f"), GetIncomingDamage());
		HandleIncomingDamage(Props, Data.EffectSpec);
	}
}

/**
 *	@brief : GE_Damage가 IncomingDamage에 넣어준 값을 실제 Health에 반영합니다
 *	@details :
 *				1. IncomingDamage는 데미지 전달용 임시 Attribute라서 사용 후 0으로 초기화합니다
 *				2. Health가 0 이하가 되면 CombatInterface를 통해 대상 캐릭터의 Die()를 호출합니다
 *				3. AttributeSet은 캐릭터 구현을 직접 몰라도 인터페이스만 보고 죽음 처리를 요청할 수 있습니다
 *				4. 무적 치트는 체력 감소와 사망 판정만 생략하며 데미지 숫자, OnHit, 피격 사운드는 유지합니다
 */
void UMetropiaAttributeSet::HandleIncomingDamage(const FEffectProperties& Props, const FGameplayEffectSpec& Spec)
{
	const float Damage = GetIncomingDamage();
	SetIncomingDamage(0.f);

	if (Damage <= 0.f)
	{
		return;
	}

	// 일단은 플레이어 캐릭터만 최소 체력이 PlayerMinHealth에서 더 안내려간다. - 20260616 창진
	// [260929] 위 제한을 해제하고 플레이어도 체력이 0까지 감소하도록 변경한다.
	const bool bIsPlayerCharacter = Props.TargetCharacter && Props.TargetCharacter->IsPlayerControlled();

	// IncomingDamage는 위에서 비웠으므로 무적을 해제해도 무시한 피해가 누적되지 않는다.
	const bool bIgnoreHealthDamage = bIsPlayerCharacter && UMetropiaCheatControllerComponent::IsPlayerInvincibilityEnabled();

	// 데미지 숫자 연출 ( 261021 : KAN-1025 )
	// 헤드샷(치명타 존 적중)이면 빨간색·큰 글씨, 샷건/미니건처럼 분산 설정이 있는 무기면 숫자를 여러 개로 나눠 보여 준다.
	// 체력 감소, 경직, 피격 이펙트는 이 데미지 한 번으로 그대로 처리한다.
	const bool bCriticalHit = Spec.GetSetByCallerMagnitude(FMetropiaGameplayTags::Get().Damage_CriticalMultiplier, false, 1.f) > 1.f + KINDA_SMALL_NUMBER;
	FMetropiaDamageNumberSplit DamageNumberSplit;
	if (const AMetropiaProjectile* SourceProjectile = Cast<AMetropiaProjectile>(Props.EffectContextHandle.GetSourceObject()))
	{
		DamageNumberSplit = SourceProjectile->DamageNumberSplit;
	}
	UBattleDamageWidget::ShowDamageOnActor(Props.TargetAvatarActor, Damage, bCriticalHit, DamageNumberSplit);

	// 넉백은 맞은 공격(무기/발사체/스킬)마다 다르다. OnHit/Die가 쓰도록 먼저 넘겨둔다. ( 260929 : KAN-799 )
	if (AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(Props.TargetCharacter))
	{
		float KnockBackPower = 0.f;
		FMetropiaAirKnockBack AirKnockBack;
		ResolveKnockBackForEffect(Props.EffectContextHandle, KnockBackPower, AirKnockBack);
		Enemy->SetIncomingKnockBack(KnockBackPower, AirKnockBack, Damage);
	}

	// 체력 변경과 피격 연출을 분리한다. 무적 치트에서는 체력을 읽거나 감소시키지 않는다.
	if (!bIgnoreHealthDamage)
	{
		const float NewHealth = GetHealth() - Damage;
		SetHealth(FMath::Clamp(NewHealth, 0.f, GetMaxHealth()));
	}

	// 피격했지만 살아있으면 OnHit을 호출한다. 죽는 타격은 아래 Die() 분기로 처리된다. - OnHit 배선
	// 무적 치트는 체력 판정을 생략하고 OnHit의 피격 화면 효과를 그대로 실행한다.
	const bool bSurvives = bIgnoreHealthDamage || GetHealth() > 0.f;
	if (bSurvives
		&& Props.TargetCharacter
		&& Props.TargetCharacter->Implements<UMetropiaCombatInterface>())
	{
		IMetropiaCombatInterface::Execute_OnHit(
			Props.TargetCharacter,   // 이벤트를 실행할 대상 (피격자)
			Props.SourceAvatarActor, // SourceActor = 공격자
			Props.TargetAvatarActor);// TargetActor = 피격자
	}

	if (MetropiaAttributeSetSound::IsEnemyTarget(Props) && MetropiaAttributeSetSound::IsPlayerSource(Props))
	{
		MetropiaAttributeSetSound::PlayEnemySFX(
			Props,
			GetEnemyAttackedSoundIdForSourceObject(Props.EffectContextHandle.GetSourceObject()));
	}

	if (bIsPlayerCharacter)
	{
		MetropiaAttributeSetSound::PlayPlayerHitSFX(Props);
	}

	// 무적 치트도 모든 피격 연출과 사운드를 마친 뒤 사망 판정 전에 종료한다.
	if (bIgnoreHealthDamage)
	{
		return;
	}

	// 플레이어는 죽음 처리하지 않고, 적/AI만 기존처럼 죽음 처리한다. - 20260616 창진
	// [260929] 플레이어도 기존 Die 경로로 사망 처리한다.
	if (!bSurvives)
	{
		if (Props.TargetCharacter && Props.TargetCharacter->Implements<UMetropiaCombatInterface>())
		{
			if (MetropiaAttributeSetSound::IsEnemyTarget(Props))
			{
				MetropiaAttributeSetSound::PlayEnemyDieSFX(Props);
			}

			UE_VLOG_UELOG(Props.TargetAvatarActor, LogMetropiaCombat, Log, TEXT("%s 죽었습니다."), *GetNameSafe(Props.TargetAvatarActor));
			IMetropiaCombatInterface::Execute_Die(Props.TargetCharacter, Props.SourceAvatarActor);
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

	if (Attribute == GetMaxStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.f, GetMaxStamina()));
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
		OutEffectProperties.SourceCharacter = Cast<ACharacter>(OutEffectProperties.SourceAvatarActor);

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

FName UMetropiaAttributeSet::GetEnemyAttackedSoundIdForSourceObject(const UObject* SourceObject)
{
	if (IsValid(SourceObject) && SourceObject->IsA<AMetropiaProjectile>())
	{
		return MetropiaAttributeSetSound::EnemyRangedAttackedSoundId;
	}

	return MetropiaAttributeSetSound::EnemyMeleeAttackedSoundId;
}

void UMetropiaAttributeSet::ResolveKnockBackForEffect(
	const FGameplayEffectContextHandle& EffectContextHandle,
	float& OutKnockBackPower,
	FMetropiaAirKnockBack& OutAirKnockBack)
{
	OutKnockBackPower = 0.f;
	OutAirKnockBack = FMetropiaAirKnockBack();

	// 총은 사격 시점의 무기 넉백이 투사체에 실려 온다. 공중 넉백 여부는 투사체(RPG 탄) BP가 정한다.
	if (const AMetropiaProjectile* Projectile = Cast<AMetropiaProjectile>(EffectContextHandle.GetSourceObject()))
	{
		OutKnockBackPower = Projectile->DamageEffectParams.KnockBackPower;
		OutAirKnockBack = Projectile->AirKnockBack;
		return;
	}

	// 수류탄처럼 어빌리티가 직접 때린 경우는 그 어빌리티 설정을 쓴다. 그 외(장판, 자기장 등)는 기본값.
	const UGameplayAbility* Ability = EffectContextHandle.GetAbilityInstance_NotReplicated();
	if (!Ability)
	{
		Ability = EffectContextHandle.GetAbility();
	}
	if (const UMetropiaDamageGameplayAbility* DamageAbility = Cast<UMetropiaDamageGameplayAbility>(Ability))
	{
		OutKnockBackPower = DamageAbility->GetResolvedKnockBackPower();
		OutAirKnockBack = DamageAbility->GetAirKnockBack();
	}
}

FName UMetropiaAttributeSet::GetPlayerHitSoundId()
{
	return MetropiaAttributeSetSound::PlayerHitSoundId;
}

void UMetropiaAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth) const
{
	UE_VLOG_UELOG(GetOwningActor(), LogMetropiaCombat, Verbose, TEXT("OnRep_Health: %f -> %f"), OldHealth.GetCurrentValue(), GetHealth());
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

void UMetropiaAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldStamina) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, Stamina, OldStamina);
}

void UMetropiaAttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, MaxStamina, OldMaxStamina);
}

void UMetropiaAttributeSet::OnRep_MoveSpeedMultiplier(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMetropiaAttributeSet, MoveSpeedMultiplier, OldValue);
}


