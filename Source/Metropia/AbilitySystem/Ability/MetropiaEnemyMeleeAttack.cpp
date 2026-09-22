#include "MetropiaEnemyMeleeAttack.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

#include "Metropia/Metropia.h"
#include "VisualLogger/VisualLogger.h"

UMetropiaEnemyMeleeAttack::UMetropiaEnemyMeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UMetropiaEnemyMeleeAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	UE_LOG(LogTemp, Display, TEXT("UMetropiaEnemyMeleeAttack::ActivateAbility TryAttack Start"));	
	
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	AActor* avatarActor = GetAvatarActorFromActorInfo(); // Avatar : 실행하는 엑터
	if (!avatarActor || !avatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	ACharacter* avatarCharacter = Cast<ACharacter>(avatarActor);
	if (!avatarCharacter)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	
	UAnimInstance* AnimInstance = avatarCharacter->GetMesh() ? avatarCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	
	FGameplayTag MontageTag = AttackMontageTag;
	if (!MontageTag.IsValid())
	{
		MontageTag = StartupInputTag;
	}
	
	if (!MontageTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("UEnemyMeleeAttack::ActivateAbility : MontageTag Invalid"));
		MontageTag = FMetropiaGameplayTags::Get().Montage_Attack_1;
	}
	
	FMontageTagContainer montageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(avatarActor, MontageTag); // 태그로 몽타주 찾기
	if (!montageTagContainer.Montage)
	{
		UE_LOG(LogTemp, Warning, TEXT("UEnemyMeleeAttack::ActivateAbility : Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	UnbindMontageDelegates(); // 초기화
	
	const float PlayResult = AnimInstance->Montage_Play(montageTagContainer.Montage); // 몽타주 실행 
	if (PlayResult <= 0.f)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	
	CurrentAnimInstance = AnimInstance;	// 현재 사용하는 abp 저장
	CurrentMontage = montageTagContainer.Montage;	// 몽타주 저장
	if (FAnimMontageInstance* montageInstance = AnimInstance->GetActiveInstanceForMontage(montageTagContainer.Montage))
	{
		CurrentMontageInstanceID = montageInstance->GetInstanceID(); // id 등록
	}
	else
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	
	// NetMulticast 함수로 뿌리기
	AMetropiaEnemyCharacterBase* enemyCharacter = Cast<AMetropiaEnemyCharacterBase>(avatarCharacter);
	if (enemyCharacter)
	{
		enemyCharacter->BroadcastMontage(montageTagContainer.Montage);		
	}
	
	// 바인드하기
	BindMontageDelegates(AnimInstance);
	
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::OnAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, montageTagContainer.Montage);
	
	UE_LOG(LogTemp, Display, TEXT("UMetropiaEnemyMeleeAttack::ActivateAbility TryAttack Succeed"));
}

void UMetropiaEnemyMeleeAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* UMetropiaEnemyMeleeAttack::GetMontage()
{
	return CurrentMontage.Get();
}

FGameplayTag UMetropiaEnemyMeleeAttack::GetMontageTag()
{
	return AttackMontageTag;
}

void UMetropiaEnemyMeleeAttack::PerformHitCheck()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World || !Avatar->HasAuthority() || !Avatar->Implements<UMetropiaCombatInterface>())
	{
		return;
	}

	FVector HitOrigin = Avatar->GetActorLocation() + Avatar->GetActorForwardVector() * AttackRange;

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaMeleeHitCheck), false);
	QueryParams.AddIgnoredActor(Avatar);

	// 충돌체 만들기
	const FCollisionShape HitShape = FCollisionShape::MakeCapsule(AttackRadius, AttackHalfHeight);
	bool bHasOverlap = World->OverlapMultiByObjectType(Overlaps, HitOrigin, FQuat::Identity, ObjectQueryParams, HitShape, QueryParams);
	
	UE_VLOG_CAPSULE(
			Avatar,
			LogMetropiaCombat,
			Log,
			HitOrigin,
			AttackHalfHeight,
			AttackRadius,
			FQuat::Identity,
			bHasOverlap ? FColor::Red : FColor::Green,
			TEXT("Attack Collision: OverlapCount=%d"),
			Overlaps.Num());
	
	if (!bHasOverlap)
	{
		return;
	}

	// 이 로그가 0이면 충돌 자체가 안 잡히는 것
	UE_LOG(LogTemp, Warning, TEXT("Overlap count: %d"), Overlaps.Num());

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!HitActor || HitActor == Avatar || DamagedActors.Contains(HitActor))
		{
			continue;
		}
		
		if (AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(HitActor))
		{
			continue;
		}

		if (!HitActor->Implements<UMetropiaCombatInterface>() || IMetropiaCombatInterface::Execute_IsDead(HitActor))
		{
			continue;
		}

		// 저스트 회피로 이 공격을 흘린 대상은 타격 자체가 없던 것으로 친다. ( KAN-724 )
		//
		// 피해만 막으면 부족하다. 아래 OnAttackToActor가 그대로 돌아서, 예를 들어
		// UMetropiaEnemyStealAmmoAttack이 탄약을 훔쳐 간다. 흘린 공격에 지갑만 털리는 셈이다.
		if (const UMetropiaJustDodgeComponent* JustDodge =
			HitActor->FindComponentByClass<UMetropiaJustDodgeComponent>())
		{
			if (JustDodge->IsDodgingAttacker(Avatar))
			{
				continue;
			}
		}

		if (!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor))
		{
			continue;
		}

		// 이 로그가 안 찍히면 HitActor 필터에서 걸리는 것
		UE_LOG(LogTemp, Warning, TEXT("Hit actor: %s"), *HitActor->GetName());

		// todo 장착한 무기 대미지 적용.
		// GetAvatarActorFromActorInfo()->FindComponentByClass<UInv_InventoryComponent>()
		
		DamagedActors.Add(HitActor);
		CallDamage(HitActor);
		OnAttackToActor(HitActor);
	}
}

void UMetropiaEnemyMeleeAttack::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	UnbindMontageDelegates();

	if (bInterrupted)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UMetropiaEnemyMeleeAttack::OnMontageNotifyBeginReceived(FName NotifyName,
                                                             const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}

	//몽타주에 심어둔 HitCheck Notify 시점에만 실제 데미지 판정을 실행합니다
	//애니메이션 타격 프레임과 게임 판정 프레임을 맞추기 위한 처리입니다
	if (NotifyName == "HitCheck") // notify 이름 확인
	{
		PerformHitCheck();
	}
}

void UMetropiaEnemyMeleeAttack::OnMontageNotifyEndReceived(FName NotifyName,
	const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}
}

void UMetropiaEnemyMeleeAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyEnd.RemoveDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
	AnimInstance->OnPlayMontageNotifyEnd.AddDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
}

void UMetropiaEnemyMeleeAttack::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
		AnimInstance->OnPlayMontageNotifyEnd.RemoveDynamic(this, &ThisClass::OnMontageNotifyEndReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}

bool UMetropiaEnemyMeleeAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaEnemyMeleeAttack::OnAttackToActor(AActor* targetActors)
{
}