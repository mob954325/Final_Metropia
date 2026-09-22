#include "MetropiaEnemyRushAttack.h"

#include "AIController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "Metropia/AbilitySystem/AbilityTask/MetropiaDashToTarget.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

UMetropiaEnemyRushAttack::UMetropiaEnemyRushAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	TargetPositionKey.AddVectorFilter(
		this,
		GET_MEMBER_NAME_CHECKED(UMetropiaEnemyRushAttack, TargetPositionKey));
	TargetPositionKey.SelectedKeyName = TEXT("TargetPosition");
}

void UMetropiaEnemyRushAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bMontageFinished = false;
	bDashFinished = false;
	bHitCheckPerformed = false;

	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (!IsValid(AvatarActor) ||
		!AvatarActor->HasAuthority() ||
		!AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ACharacter* AvatarCharacter = Cast<ACharacter>(AvatarActor);
	if (!IsValid(AvatarCharacter))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AAIController* AIController = Cast<AAIController>(AvatarCharacter->GetController());
	UBlackboardComponent* BlackboardComponent = AIController ? AIController->GetBlackboardComponent() : nullptr;
	if (!IsValid(BlackboardComponent) ||
		TargetPositionKey.SelectedKeyName.IsNone() ||
		!BlackboardComponent->IsVectorValueSet(TargetPositionKey.SelectedKeyName))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (DashSpeed <= KINDA_SMALL_NUMBER ||
		DashDistance <= KINDA_SMALL_NUMBER ||
		MaxDashTime <= KINDA_SMALL_NUMBER)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FVector TargetLocation = BlackboardComponent->GetValueAsVector(TargetPositionKey.SelectedKeyName);

	const FGameplayTag MontageTag = AttackMontageTag.IsValid() ? AttackMontageTag : StartupInputTag;
	if (!MontageTag.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMontageTagContainer MontageTagContainer =
		IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!IsValid(MontageTagContainer.Montage))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("UMetropiaEnemyRushAttack::ActivateAbility Montage not found for tag [%s]"),
			*MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAnimInstance* AnimInstance = AvatarCharacter->GetMesh()
		? AvatarCharacter->GetMesh()->GetAnimInstance()
		: nullptr;
	if (!IsValid(AnimInstance))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();
	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	CurrentMontageInstanceID = INDEX_NONE;

	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this,
			NAME_None,
			MontageTagContainer.Montage);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnRushMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnRushMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnRushMontageCancelled);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnRushMontageCancelled);
	MontageTask->ReadyForActivation();

	if (!IsActive())
	{
		return;
	}

	FAnimMontageInstance* MontageInstance =
		AnimInstance->GetActiveInstanceForMontage(MontageTagContainer.Montage);
	if (!MontageInstance)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CurrentMontageInstanceID = MontageInstance->GetInstanceID();
	BindMontageDelegates(AnimInstance);

	// Ability Task 내용 
	UMetropiaDashToTarget* DashTask = UMetropiaDashToTarget::CreateDashToTarget(
		this,
		AvatarCharacter,
		TargetLocation,
		DashSpeed,
		DashDistance,
		MaxDashTime,
		ReachDistance,
		StuckTimeLimit,
		StuckMoveRatio);
	if (!DashTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	DashTask->OnCompleted.AddDynamic(this, &ThisClass::OnDashFinished);
	DashTask->OnFailed.AddDynamic(this, &ThisClass::OnDashFailed);
	DashTask->ReadyForActivation();
}

void UMetropiaEnemyRushAttack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	UnbindMontageDelegates();
	bMontageFinished = false;
	bDashFinished = false;
	bHitCheckPerformed = false;

	Super::EndAbility(
		Handle,
		ActorInfo,
		ActivationInfo,
		bReplicateEndAbility,
		bWasCancelled);
}

UAnimMontage* UMetropiaEnemyRushAttack::GetMontage()
{
	return CurrentMontage.Get();
}

FGameplayTag UMetropiaEnemyRushAttack::GetMontageTag()
{
	return AttackMontageTag;
}

void UMetropiaEnemyRushAttack::PerformHitCheck()
{
	if (bHitCheckPerformed)
	{
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!IsValid(AvatarActor) ||
		!World ||
		!AvatarActor->HasAuthority() ||
		!AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		return;
	}

	bHitCheckPerformed = true;

	const FVector HitOrigin =
		AvatarActor->GetActorLocation() + AvatarActor->GetActorForwardVector() * AttackRange;

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaRushHitCheck), false);
	QueryParams.AddIgnoredActor(AvatarActor);

	const FCollisionShape HitShape = FCollisionShape::MakeCapsule(AttackRadius, AttackHalfHeight);
	if (!World->OverlapMultiByObjectType(
		Overlaps,
		HitOrigin,
		FQuat::Identity,
		ObjectQueryParams,
		HitShape,
		QueryParams))
	{
		return;
	}

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!IsValid(HitActor) ||
			HitActor == AvatarActor ||
			DamagedActors.Contains(HitActor) ||
			HitActor->IsA<AMetropiaEnemyCharacterBase>())
		{
			continue;
		}

		if (!HitActor->Implements<UMetropiaCombatInterface>() ||
			IMetropiaCombatInterface::Execute_IsDead(HitActor) ||
			!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor))
		{
			continue;
		}

		DamagedActors.Add(HitActor);
		ApplyRushDamage(HitActor);
	}
}

void UMetropiaEnemyRushAttack::OnRushMontageFinished()
{
	if (!IsActive())
	{
		return;
	}

	bMontageFinished = true;
	TryFinishRushAttack();
}

void UMetropiaEnemyRushAttack::OnRushMontageCancelled()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
}

void UMetropiaEnemyRushAttack::OnDashFinished()
{
	if (!IsActive())
	{
		return;
	}

	bDashFinished = true;
	TryFinishRushAttack();
}

void UMetropiaEnemyRushAttack::OnDashFailed()
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
}

void UMetropiaEnemyRushAttack::OnMontageNotifyBeginReceived(
	FName NotifyName,
	const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (NotifyName == HitCheckNotifyName && IsNotifyValid(BranchingPointNotifyPayload))
	{
		PerformHitCheck();
	}
}

void UMetropiaEnemyRushAttack::TryFinishRushAttack()
{
	if (IsActive() && bMontageFinished && bDashFinished)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UMetropiaEnemyRushAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!IsValid(AnimInstance))
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(
		this,
		&ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(
		this,
		&ThisClass::OnMontageNotifyBeginReceived);
}

void UMetropiaEnemyRushAttack::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(
			this,
			&ThisClass::OnMontageNotifyBeginReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}

bool UMetropiaEnemyRushAttack::IsNotifyValid(
	const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaEnemyRushAttack::ApplyRushDamage(AActor* OtherActor)
{
	AMetropiaCharacter* TargetCharacter = Cast<AMetropiaCharacter>(OtherActor);

	if (!IsValid(TargetCharacter))
	{
		return;
	}

	if (!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetCharacter))
	{
		return;
	}

	CallDamage(TargetCharacter);
}
