#include "MetropiaEnemyGhost.h"

#include "GameplayAbilitySpec.h"
#include "TimerManager.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "Metropia/AbilitySystem/Ability/MetropiaInvisibleAbility.h"

AMetropiaEnemyGhost::AMetropiaEnemyGhost()
{
	PrimaryActorTick.bCanEverTick = false;
	bCanBleed = false;
}

void AMetropiaEnemyGhost::BeginPlay()
{
	Super::BeginPlay();
	
	CachingInvisibleAbility();
	TryCreateInvisibleTimer();
}

void AMetropiaEnemyGhost::EndPlay(const EEndPlayReason::Type EndPlayReason)
{	
	Super::EndPlay(EndPlayReason);
}

void AMetropiaEnemyGhost::OnHit_Implementation(AActor* SourceActor, AActor* TargetActor)
{
	Super::OnHit_Implementation(SourceActor, TargetActor);
	
	// 투명 어빌리티 해제
	bCanInvisible = false;

	// 기존 투명 주기 중단
	GetWorldTimerManager().ClearTimer(InvisibleTimerHandle);

	// 현재 투명 상태 종료
	DeActiveInvisible();

	GetWorldTimerManager().ClearTimer(HitDelayTimerHandle);

	GetWorldTimerManager().SetTimer(
		HitDelayTimerHandle,
		this,
		&AMetropiaEnemyGhost::OnHitTimer,
		HitDelay,
		false);
}

void AMetropiaEnemyGhost::Die_Implementation(AActor* SourceActor)
{
	Super::Die_Implementation(SourceActor);
	DeActiveInvisible();
	ClearTimers();
}

void AMetropiaEnemyGhost::OnEnterPool()
{
	// 숨겨진 채 쉬므로 페이드 없이 어빌리티를 끝낸다. 투명 상태 태그는 EndAbility가 균형을 맞춰 뺀다.
	if (AbilitySystemComponent && CachedInvisibleAbilityHandle.IsValid())
	{
		AbilitySystemComponent->CancelAbilityHandle(CachedInvisibleAbilityHandle);
	}
	ClearTimers();
}

void AMetropiaEnemyGhost::OnResetForReuse()
{
	// 어빌리티는 다시 부여하지 않으므로 BeginPlay에서 캐시한 핸들이 그대로 유효하다.
	bCanInvisible = true;
	TryCreateInvisibleTimer();
}

void AMetropiaEnemyGhost::CachingInvisibleAbility()
{
	for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
	{
		const UMetropiaGameplayAbility* AbilityCDO = Cast<UMetropiaGameplayAbility>(AbilitySpec.Ability);
		if (AbilityCDO && AbilityCDO->StartupInputTag.MatchesTagExact(InvisibleTag))
		{
			CachedInvisibleAbilityHandle = AbilitySpec.Handle;
			UE_LOG(LogTemp, Display, TEXT("Invisible Ability Cached."));
			break;
		}	
	}
	
	UE_LOG(LogTemp, Display, TEXT("Failed to cache invisible ability."));
}

void AMetropiaEnemyGhost::OnHitTimer()
{
	UE_LOG(LogTemp, Display, TEXT("AMetropiaEnemyGhost::OnHitTimer : Can invisible timer"));
	bCanInvisible = true;
	TryCreateInvisibleTimer();
}

/**
 * @brief 투명 상태 조절하는 타이머 함수
 * @author 이성호
 * @details 투명상태면 종료 후 비투명 타이머를 생성하고 어빌리티를 종료한다.
 *			비투명 상태면 투명 상태 타이머를 생성 후 어빌리티를 실행한다.
 */
void AMetropiaEnemyGhost::TryCreateInvisibleTimer()
{
	if (!HasAuthority() || !AbilitySystemComponent || !InvisibleStateTag.IsValid())
	{
		return;
	}
	
	if (!CachedInvisibleAbilityHandle.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Invisible Ability Handle Invalid"));
		return;
	}
	
	float NextDelay = UnInvisibleTime;
	if (IsActiveInvisible())
	{
		DeActiveInvisible();
		UE_LOG(LogTemp, Display, TEXT("Active DeActiveInvisible Active"));
	}
	else if (bCanInvisible && AbilitySystemComponent->TryActivateAbility(CachedInvisibleAbilityHandle))
	{
		NextDelay = InvisibleTime;
		UE_LOG(LogTemp, Display, TEXT("Active Invisible Active"));
	}
	
	if (GetWorldTimerManager().IsTimerActive(InvisibleTimerHandle))
	{
		// 실행 중인 타이머가 있으면 중지 후 다시 생성
		GetWorldTimerManager().ClearTimer(InvisibleTimerHandle); 
	}
	
	GetWorldTimerManager().SetTimer(
		InvisibleTimerHandle,
		this,
		&AMetropiaEnemyGhost::TryCreateInvisibleTimer,
		NextDelay,
		false);
}

bool AMetropiaEnemyGhost::IsActiveInvisible() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(InvisibleStateTag);
}

void AMetropiaEnemyGhost::DeActiveInvisible() const
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	if (!CachedInvisibleAbilityHandle.IsValid())
	{
		return;
	}

	FGameplayAbilitySpec* AbilitySpec = AbilitySystemComponent->FindAbilitySpecFromHandle(CachedInvisibleAbilityHandle);

	if (!AbilitySpec)
	{
		return;
	}

	UMetropiaInvisibleAbility* InvisibleAbility = Cast<UMetropiaInvisibleAbility>(AbilitySpec->GetPrimaryInstance());

	if (!InvisibleAbility)
	{
		return;
	}

	InvisibleAbility->RequestRestoreInvisible();
}

void AMetropiaEnemyGhost::OnTryAttack()
{
	if (IsActiveInvisible())
	{
		TryCreateInvisibleTimer();	
	}
}

void AMetropiaEnemyGhost::ClearTimers()
{
	GetWorldTimerManager().ClearTimer(HitDelayTimerHandle);
	GetWorldTimerManager().ClearTimer(InvisibleTimerHandle);
}
