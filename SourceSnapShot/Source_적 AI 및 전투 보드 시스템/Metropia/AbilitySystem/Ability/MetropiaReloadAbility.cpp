#include "MetropiaReloadAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

namespace MetropiaReloadProcess
{
	constexpr float TickInterval = 0.05f;
}

UMetropiaReloadAbility::UMetropiaReloadAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_Reloading);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
}

void UMetropiaReloadAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent) || !InventoryComponent->CanReloadEquippedWeapon())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(AvatarActor);
	if (!IsValid(MetropiaCharacter) || !AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = ReloadMontageTag.IsValid() ? ReloadMontageTag : GameplayTags.Montage_Reload;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!IsValid(MontageTagContainer.Montage))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaReloadAbility: Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		MontageTagContainer.Montage);
	if (!IsValid(MontageTask))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MetropiaCharacter->SetCombatReloading(true);

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnReloadMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnReloadMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnReloadMontageCancelled);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnReloadMontageCancelled);
	MontageTask->ReadyForActivation();

	const ACharacter* AvatarCharacter = MetropiaCharacter;
	const USkeletalMeshComponent* MeshComponent = AvatarCharacter
		? AvatarCharacter->GetMesh()
		: AvatarActor->FindComponentByClass<USkeletalMeshComponent>();
	UAnimInstance* AnimInstance = MeshComponent ? MeshComponent->GetAnimInstance() : nullptr;
	if (!IsValid(AnimInstance))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();
	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	bReloadAppliedForCurrentActivation = false;

	if (const FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageTagContainer.Montage))
	{
		CurrentMontageInstanceID = MontageInstance->GetInstanceID();
	}
	else
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	BindMontageDelegates(AnimInstance);
	StartReloadProcessHUD(MontageTagContainer.Montage->GetPlayLength());
}

void UMetropiaReloadAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	StopReloadProcessHUD(true);
	UnbindMontageDelegates();
	bReloadAppliedForCurrentActivation = false;
	if (AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo()))
	{
		MetropiaCharacter->SetCombatReloading(false);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaReloadAbility::OnReloadMontageFinished()
{
	if (!IsActive())
	{
		return;
	}

	if (ShouldApplyReloadWhenMontageFinishes(bReloadAppliedForCurrentActivation))
	{
		TryApplyReloadToEquippedWeapon();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UMetropiaReloadAbility::OnReloadMontageCancelled()
{
	if (!IsActive())
	{
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UMetropiaReloadAbility::OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	if (NotifyName == ReloadNotifyName && IsNotifyValid(BranchingPointNotifyPayload))
	{
		HandleReloadNotify();
	}
}

void UMetropiaReloadAbility::HandleReloadNotify()
{
	TryApplyReloadToEquippedWeapon();
}

bool UMetropiaReloadAbility::TryApplyReloadToEquippedWeapon()
{
	if (bReloadAppliedForCurrentActivation)
	{
		return false;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor) || !AvatarActor->HasAuthority())
	{
		return false;
	}

	UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent) || !InventoryComponent->CanReloadEquippedWeapon())
	{
		return false;
	}

	if (InventoryComponent->ReloadEquippedWeapon())
	{
		bReloadAppliedForCurrentActivation = true;
		return true;
	}

	return false;
}

bool UMetropiaReloadAbility::ShouldApplyReloadWhenMontageFinishes(bool bReloadApplied)
{
	return !bReloadApplied;
}

bool UMetropiaReloadAbility::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaReloadAbility::BindMontageDelegates(UAnimInstance* AnimInstance)
{
	if (!IsValid(AnimInstance))
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
}

void UMetropiaReloadAbility::UnbindMontageDelegates()
{
	if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBeginReceived);
	}

	CurrentAnimInstance.Reset();
	CurrentMontage.Reset();
	CurrentMontageInstanceID = INDEX_NONE;
}

float UMetropiaReloadAbility::CalculateReloadProcessPercent(float Duration, float ElapsedTime)
{
	if (Duration <= 0.0f)
	{
		return 1.0f;
	}

	return FMath::Clamp(ElapsedTime / Duration, 0.0f, 1.0f);
}

int32 UMetropiaReloadAbility::CalculateReloadRemainingSeconds(float Duration, float ElapsedTime)
{
	const float RemainingTime = FMath::Max(0.0f, Duration - ElapsedTime);
	return FMath::Max(0, FMath::CeilToInt(RemainingTime));
}

UObject* UMetropiaReloadAbility::GetReloadProcessHUDContextObject() const
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return nullptr;
	}

	return PlayerController;
}

void UMetropiaReloadAbility::StartReloadProcessHUD(float Duration)
{
	UObject* HUDContextObject = GetReloadProcessHUDContextObject();
	if (!IsValid(HUDContextObject))
	{
		return;
	}

	UWorld* World = HUDContextObject->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	StopReloadProcessHUD(false);

	ReloadProcessDuration = FMath::Max(0.0f, Duration);
	ReloadProcessStartTime = World->GetTimeSeconds();

	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_ShowProcessWaiting(HUDContextObject);
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(
		HUDContextObject,
		CalculateReloadProcessPercent(ReloadProcessDuration, 0.0f),
		CalculateReloadRemainingSeconds(ReloadProcessDuration, 0.0f));

	if (ReloadProcessDuration <= 0.0f)
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		ReloadProcessTimerHandle,
		this,
		&ThisClass::UpdateReloadProcessHUD,
		MetropiaReloadProcess::TickInterval,
		true);
}

void UMetropiaReloadAbility::UpdateReloadProcessHUD()
{
	UObject* HUDContextObject = GetReloadProcessHUDContextObject();
	UWorld* World = IsValid(HUDContextObject) ? HUDContextObject->GetWorld() : GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (!IsValid(HUDContextObject))
	{
		World->GetTimerManager().ClearTimer(ReloadProcessTimerHandle);
		return;
	}

	const float ElapsedTime = FMath::Max(0.0f, World->GetTimeSeconds() - ReloadProcessStartTime);
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(
		HUDContextObject,
		CalculateReloadProcessPercent(ReloadProcessDuration, ElapsedTime),
		CalculateReloadRemainingSeconds(ReloadProcessDuration, ElapsedTime));

	if (ElapsedTime >= ReloadProcessDuration)
	{
		World->GetTimerManager().ClearTimer(ReloadProcessTimerHandle);
	}
}

void UMetropiaReloadAbility::StopReloadProcessHUD(bool bHideWidget)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadProcessTimerHandle);
	}

	if (bHideWidget)
	{
		if (UObject* HUDContextObject = GetReloadProcessHUDContextObject())
		{
			UMetropiaWidgetFunctionLibrary::UBattleMainWidget_HideProcessWaiting(HUDContextObject);
		}
	}

	ReloadProcessDuration = 0.0f;
	ReloadProcessStartTime = 0.0f;
}
