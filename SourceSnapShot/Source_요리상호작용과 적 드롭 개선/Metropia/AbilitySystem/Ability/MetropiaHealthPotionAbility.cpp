#include "MetropiaHealthPotionAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/PlayerController.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

namespace MetropiaHealthPotionProcess
{
	constexpr float TickInterval = 0.05f;
}

UMetropiaHealthPotionAbility::UMetropiaHealthPotionAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_UsingHealthPotion);
	ActivationBlockedTags.AddTag(GameplayTags.State_UsingHealthPotion);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
}

void UMetropiaHealthPotionAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UMetropiaInventoryControllerComponent* InventoryController = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(AvatarActor);
	UInv_InventoryItem* HealthPotionItem = IsValid(InventoryController) ? InventoryController->FindTopLeftHealthPotionItem() : nullptr;
	if (!IsValid(HealthPotionItem))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(AvatarActor);
	if (!IsValid(MetropiaCharacter) || !AvatarActor->Implements<UMetropiaCombatInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	const FGameplayTag MontageTag = HealthPotionMontageTag.IsValid() ? HealthPotionMontageTag : GameplayTags.Montage_HealthPotion;
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(AvatarActor, MontageTag);
	if (!IsValid(MontageTagContainer.Montage))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaHealthPotionAbility: Montage not found for tag [%s]"), *MontageTag.ToString());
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

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnHealthPotionMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnHealthPotionMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnHealthPotionMontageCancelled);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnHealthPotionMontageCancelled);
	MontageTask->ReadyForActivation();

	PendingHealthPotionItem = HealthPotionItem;
	bHealthPotionAppliedForCurrentActivation = false;
	StartHealthPotionProcessHUD(MontageTagContainer.Montage->GetPlayLength());
}

void UMetropiaHealthPotionAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	StopHealthPotionProcessHUD(true);
	bHealthPotionAppliedForCurrentActivation = false;
	PendingHealthPotionItem.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaHealthPotionAbility::OnHealthPotionMontageFinished()
{
	if (!IsActive())
	{
		return;
	}

	if (ShouldApplyHealthPotionWhenMontageFinishes(bHealthPotionAppliedForCurrentActivation))
	{
		TryApplyHealthPotion();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UMetropiaHealthPotionAbility::OnHealthPotionMontageCancelled()
{
	if (!IsActive())
	{
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

bool UMetropiaHealthPotionAbility::TryApplyHealthPotion()
{
	if (bHealthPotionAppliedForCurrentActivation)
	{
		return false;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor) || !AvatarActor->HasAuthority())
	{
		return false;
	}

	UInv_InventoryItem* HealthPotionItem = PendingHealthPotionItem.Get();
	if (!IsValid(HealthPotionItem))
	{
		return false;
	}

	UMetropiaInventoryControllerComponent* InventoryController = UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(AvatarActor);
	if (!IsValid(InventoryController))
	{
		return false;
	}

	if (InventoryController->ApplyHealthPotion(HealthPotionItem))
	{
		bHealthPotionAppliedForCurrentActivation = true;
		return true;
	}

	return false;
}

bool UMetropiaHealthPotionAbility::ShouldApplyHealthPotionWhenMontageFinishes(bool bApplied)
{
	return !bApplied;
}

UObject* UMetropiaHealthPotionAbility::GetHealthPotionProcessHUDContextObject() const
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return nullptr;
	}

	return PlayerController;
}

void UMetropiaHealthPotionAbility::StartHealthPotionProcessHUD(float Duration)
{
	UObject* HUDContextObject = GetHealthPotionProcessHUDContextObject();
	if (!IsValid(HUDContextObject))
	{
		return;
	}

	UWorld* World = HUDContextObject->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	StopHealthPotionProcessHUD(false);

	HealthPotionProcessDuration = FMath::Max(0.0f, Duration);
	HealthPotionProcessStartTime = World->GetTimeSeconds();

	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_ShowProcessWaiting(HUDContextObject, FText::FromString(TEXT("회복")));
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(
		HUDContextObject,
		CalculateProcessPercent(HealthPotionProcessDuration, 0.0f),
		CalculateProcessRemainingSeconds(HealthPotionProcessDuration, 0.0f));

	if (HealthPotionProcessDuration <= 0.0f)
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		HealthPotionProcessTimerHandle,
		this,
		&ThisClass::UpdateHealthPotionProcessHUD,
		MetropiaHealthPotionProcess::TickInterval,
		true);
}

void UMetropiaHealthPotionAbility::UpdateHealthPotionProcessHUD()
{
	UObject* HUDContextObject = GetHealthPotionProcessHUDContextObject();
	UWorld* World = IsValid(HUDContextObject) ? HUDContextObject->GetWorld() : GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (!IsValid(HUDContextObject))
	{
		World->GetTimerManager().ClearTimer(HealthPotionProcessTimerHandle);
		return;
	}

	const float ElapsedTime = FMath::Max(0.0f, World->GetTimeSeconds() - HealthPotionProcessStartTime);
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(
		HUDContextObject,
		CalculateProcessPercent(HealthPotionProcessDuration, ElapsedTime),
		CalculateProcessRemainingSeconds(HealthPotionProcessDuration, ElapsedTime));

	if (ElapsedTime >= HealthPotionProcessDuration)
	{
		World->GetTimerManager().ClearTimer(HealthPotionProcessTimerHandle);
	}
}

void UMetropiaHealthPotionAbility::StopHealthPotionProcessHUD(bool bHideWidget)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HealthPotionProcessTimerHandle);
	}

	if (bHideWidget)
	{
		if (UObject* HUDContextObject = GetHealthPotionProcessHUDContextObject())
		{
			UMetropiaWidgetFunctionLibrary::UBattleMainWidget_HideProcessWaiting(HUDContextObject);
		}
	}

	HealthPotionProcessDuration = 0.0f;
	HealthPotionProcessStartTime = 0.0f;
}
