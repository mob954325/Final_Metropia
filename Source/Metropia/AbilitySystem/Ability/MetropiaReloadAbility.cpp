/*
* [261103] 다 채운 장전도 끝나면 장전 쿨다운을 지워 사격 직후 R이 바로 들어가게 함(KAN-1123)
* [261027] 탄을 채우지 못하고 끊긴 장전은 장전 쿨다운도 지워 바로 다시 장전할 수 있게 함(KAN-1076)
* [261026] HUD 위 장전 진행 표시(장전 중... N초) 제거, 조준선 게이지용 진행 정보만 기록(KAN-1057)
* [260812] 장전 위젯 컨트롤러가 읽어갈 진행 정보 getter 추가
*/

#include "MetropiaReloadAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaReloadAbility::UMetropiaReloadAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_Reloading);
	ActivationBlockedTags.AddTag(GameplayTags.State_Reloading);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);

	// KAN-364: CancelAbilities()는 ActivationOwnedTags가 아니라 이 AssetTags를 기준으로 어빌리티를 찾는다.
	// 피격 시 AMetropiaCharacter::GetHitAbilityCancelExclusionTags()로 장전을 취소 대상에서 빼려면
	// 여기에도 State.Reloading이 있어야 한다. (UMetropiaRunAbility와 같은 이유)
	SetAssetTags(FGameplayTagContainer(GameplayTags.State_Reloading));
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
		MontageTagContainer.Montage,
		ReloadMontagePlayRate);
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

	bReloadAppliedForCurrentActivation = false;
	StartReloadProcessHUD(
		CalculateReloadDuration(MontageTagContainer.Montage->GetPlayLength(), ReloadMontagePlayRate));
}

void UMetropiaReloadAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	StopReloadProcessHUD();

	// 장전이 끝나면(다 채웠든 끊겼든) 장전 쿨다운을 지운다. ( 261027 : KAN-1076, 261103 : KAN-1123 )
	// 쿨다운(GA BP의 GE_ReloadAbilityCoolDown, 3초)은 시작할 때 걸리므로, 지우지 않으면 장전이 끝난 뒤에도
	// 시작부터 3초가 지날 때까지 R이 막혔다. 다 채운 뒤 한 발 쏘고 R을 누르면 늦게 들어가던 원인이다.
	// 장전 중 재진입은 State.Reloading이 막고, 탄창이 가득 차 있으면 CanReloadEquippedWeapon이 막으므로 쿨다운이 없어도 된다.
	const FGameplayTagContainer* CooldownTags = GetCooldownTags();
	UAbilitySystemComponent* AbilitySystemComponent = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (CooldownTags && !CooldownTags->IsEmpty() && AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveActiveEffectsWithGrantedTags(*CooldownTags);
	}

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

float UMetropiaReloadAbility::CalculateReloadDuration(float MontagePlayLength, float PlayRate)
{
	// 배수가 0 이하로 들어오면 장전이 영원히 끝나지 않는 것으로 계산된다. 1배속으로 되돌린다.
	if (PlayRate <= 0.0f)
	{
		return MontagePlayLength;
	}

	return MontagePlayLength / PlayRate;
}

float UMetropiaReloadAbility::GetReloadProcessDuration() const
{
	return ReloadProcessDuration;
}

float UMetropiaReloadAbility::GetReloadProcessStartTime() const
{
	return ReloadProcessStartTime;
}

void UMetropiaReloadAbility::StartReloadProcessHUD(float Duration)
{
	// [261026] HUD 위 "장전 중... N초" 진행 표시는 띄우지 않는다(KAN-1057).
	// 조준선 장전 게이지(UMetropiaReloadWidgetController)가 읽을 진행 정보만 기록한다.
	const UWorld* World = GetWorld();
	ReloadProcessDuration = FMath::Max(0.0f, Duration);
	ReloadProcessStartTime = IsValid(World) ? World->GetTimeSeconds() : 0.0f;
}

void UMetropiaReloadAbility::StopReloadProcessHUD()
{
	ReloadProcessDuration = 0.0f;
	ReloadProcessStartTime = 0.0f;
}
