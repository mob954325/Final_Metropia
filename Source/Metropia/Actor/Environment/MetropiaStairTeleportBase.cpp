#include "MetropiaStairTeleportBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/AbilitySystem/Ability/MetropiaGameplayAbility.h"
#include "Metropia/Character/MetropiaCharacter.h"

AMetropiaStairTeleportBase::AMetropiaStairTeleportBase()
{
	// 시퀀스 끝을 알려 주는 이벤트가 BP에 없어서 매 프레임 플래그만 본다. 계단마다 하나라 비용은 무시할 만하다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

bool AMetropiaStairTeleportBase::ShouldRecheckTriggers(
	const bool bWasTeleporting, const bool bIsTeleporting, const bool bEndedSequenceWasRecheck)
{
	return bWasTeleporting && !bIsTeleporting && !bEndedSequenceWasRecheck;
}

void AMetropiaStairTeleportBase::BeginPlay()
{
	Super::BeginPlay();

	TeleportingFlagProperty = FindFProperty<FBoolProperty>(GetClass(), TeleportingFlagName);
	if (!TeleportingFlagProperty)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaStairTeleportBase: %s에 bool 변수 '%s'가 없어 재진입 확인을 하지 않는다"),
			*GetNameSafe(GetClass()), *TeleportingFlagName.ToString());
	}

	TeleportPlayerProperty = FindFProperty<FObjectPropertyBase>(GetClass(), TeleportPlayerVariableName);
}

void AMetropiaStairTeleportBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 시퀀스 도중 레벨이 내려가도 플레이어가 잠긴 채 남지 않게 한다.
	UnlockPlayerAbilities();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaStairTeleportBase::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bIsTeleporting = IsTeleportingFlagSet();
	if (!bWasTeleporting && bIsTeleporting)
	{
		LockPlayerAbilities();
	}
	else if (bWasTeleporting && !bIsTeleporting)
	{
		UnlockPlayerAbilities();

		const bool bEndedSequenceWasRecheck = bCurrentSequenceIsRecheck;
		bCurrentSequenceIsRecheck = false;

		if (ShouldRecheckTriggers(bWasTeleporting, bIsTeleporting, bEndedSequenceWasRecheck))
		{
			bCurrentSequenceIsRecheck = TryRefireOverlappedTrigger();
			if (bCurrentSequenceIsRecheck)
			{
				LockPlayerAbilities();
			}
		}
	}

	// 다시 알렸으면 BP가 그 자리에서 플래그를 켰으므로 다시 읽는다.
	bWasTeleporting = IsTeleportingFlagSet();
}

bool AMetropiaStairTeleportBase::IsTeleportingFlagSet() const
{
	return TeleportingFlagProperty && TeleportingFlagProperty->GetPropertyValue_InContainer(this);
}

APawn* AMetropiaStairTeleportBase::FindTeleportingPawn() const
{
	if (TeleportPlayerProperty)
	{
		if (APawn* Pawn = Cast<APawn>(TeleportPlayerProperty->GetObjectPropertyValue_InContainer(this)))
		{
			return Pawn;
		}
	}

	// BP 변수를 못 찾으면 로컬 플레이어로 대신한다. BP도 플레이어 컨트롤러 0번을 쓴다.
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

void AMetropiaStairTeleportBase::LockPlayerAbilities()
{
	APawn* Pawn = FindTeleportingPawn();
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	// 이미 켜진 사격 등은 여기서 끊는다. 피격 때와 같은 기준을 써서 재장전만 살린다. (AMetropiaCharacter::OnHit 참고)
	const FGameplayTagContainer ExcludedFromCancel = AMetropiaCharacter::GetHitAbilityCancelExclusionTags();
	AbilitySystemComponent->CancelAbilities(nullptr, &ExcludedFromCancel);

	// 구르기는 SetCanBeCanceled(false)라 위 취소에 걸리지 않는다. 이동은 몽타주 루트모션이 하므로 몽타주를 멈춰
	// 끊는다. 멈춘 몽타주는 Interrupted로 끝나고, 구르기 어빌리티는 그 콜백에서 스스로 끝난다.
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->StopAllMontages(0.1f);
		}
	}

	if (LockedAbilitySystem.Get() != AbilitySystemComponent)
	{
		UnlockPlayerAbilities();
		AbilitySystemComponent->AddLooseGameplayTag(TAG_State_AbilityLocked);
		LockedAbilitySystem = AbilitySystemComponent;
	}
}

void AMetropiaStairTeleportBase::UnlockPlayerAbilities()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = LockedAbilitySystem.Get())
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(TAG_State_AbilityLocked);
	}
	LockedAbilitySystem.Reset();
}

bool AMetropiaStairTeleportBase::TryRefireOverlappedTrigger()
{
	TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(this);
	for (UPrimitiveComponent* Trigger : PrimitiveComponents)
	{
		if (!IsValid(Trigger) || !TriggerComponentNames.Contains(Trigger->GetFName()))
		{
			continue;
		}

		TArray<AActor*> OverlappingPawns;
		Trigger->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());
		for (AActor* OverlappingActor : OverlappingPawns)
		{
			APawn* Pawn = Cast<APawn>(OverlappingActor);
			if (!IsValid(Pawn) || !Pawn->IsPlayerControlled())
			{
				continue;
			}

			// BP의 BeginOverlap 이벤트가 받는 인자 그대로 다시 보낸다. 캐릭터 캐스팅과 가드는 BP가 한다.
			Trigger->OnComponentBeginOverlap.Broadcast(
				Trigger, Pawn, Cast<UPrimitiveComponent>(Pawn->GetRootComponent()), 0, false, FHitResult());
			return IsTeleportingFlagSet();
		}
	}

	return false;
}
