/**
 * @class : Ability에서 근접 전투의 데미지를 관리하는 UMetropiaMeleeAttack 클래스입니다
 * @authors : 이창진
 */


#include "MetropiaMeleeAttack.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "GameFramework/Character.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"

namespace MetropiaMeleeAttackTags
{
	/**
	 * @brief : 콤보 공격을 위한 애님 몽타주에 넣을 Notify 이름입니다
	 * @details :
	 *		ComboBegin ~ ComboEnd 사이만 다음 콤보 입력을 허용합니다
	 */
	static const FName ComboBeginNotifyName(TEXT("ComboBegin"));
	static const FName ComboEndNotifyName(TEXT("ComboEnd"));
	static const FName ComboWindowNotifyName(TEXT("Combo"));
	static const FName HitCheckNotifyName(TEXT("HitCheck"));
	static constexpr float ComboWindowTimeTolerance = KINDA_SMALL_NUMBER;

	static FString BoolString(const bool bValue)
	{
		return bValue ? TEXT("true") : TEXT("false");
	}

	static FString TagString(const FGameplayTag& Tag)
	{
		return Tag.IsValid() ? Tag.ToString() : TEXT("<invalid>");
	}

	static FGameplayTag ResolveTag(const FGameplayTag& CachedTag, const TCHAR* TagName)
	{
		if (CachedTag.IsValid())
		{
			return CachedTag;
		}

		return FGameplayTag::RequestGameplayTag(FName(TagName), false);
	}

	/**
	 * @brief : 현재 몽타주 안에서 원하는 Notify 시점을 찾아냅니다
	 * @details :
	 * 		Montage Notify delegate가 에셋 상태에 따라 불안정할 수 있어서,
	 * 		타이머 기반 콤보 윈도우 fallback에도 같은 데이터를 사용합니다
	 */
	static bool TryGetNotifyTriggerTime(const UAnimMontage* Montage, const FName NotifyName, float& OutTriggerTime)
	{
		if (!Montage)
		{
			return false;
		}

		for (const FAnimNotifyEvent& NotifyEvent : Montage->Notifies)
		{
			if (FName(NotifyEvent.GetNotifyEventName()) == NotifyName)
			{
				OutTriggerTime = NotifyEvent.GetTriggerTime();
				return true;
			}
		}

		return false;
	}
}

UMetropiaMeleeAttack::UMetropiaMeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InputActivationPriority = 10;

	ActivationBlockedTags.AddTag(FMetropiaGameplayTags::Get().State_Rolling);

	// 스킬이 바닥을 고르는 중에는 공격이 나가면 안 된다. 입력 가드가 뚫려도 여기서 막힌다.
	// ( KAN-720 QA: 좌클릭 유지가 InputTagHeld로 총을 발사하던 건 )
	ActivationBlockedTags.AddTag(FMetropiaGameplayTags::Get().State_SkillTargeting);
}

bool UMetropiaMeleeAttack::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const bool bSuperCanActivate = Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
	const bool bHasEquippedMeleeWeapon = HasEquippedMeleeWeapon(ActorInfo);
	const bool bCanActivate = bSuperCanActivate && bHasEquippedMeleeWeapon;
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Melee][CanActivate] ability=%s class=%s super=%s hasMeleeWeapon=%s result=%s startupInput=%s priority=%d blockedTags=%s avatar=%s owner=%s"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *MetropiaMeleeAttackTags::BoolString(bSuperCanActivate),
		// *MetropiaMeleeAttackTags::BoolString(bHasEquippedMeleeWeapon),
		// *MetropiaMeleeAttackTags::BoolString(bCanActivate),
		// *MetropiaMeleeAttackTags::TagString(StartupInputTag),
		// InputActivationPriority,
		// *ActivationBlockedTags.ToStringSimple(),
		// *GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr),
		// *GetNameSafe(ActorInfo ? ActorInfo->OwnerActor.Get() : nullptr));
	return bCanActivate;
}

/**
	 * @brief : 근접 콤보 어택 ability를 시작하는 함수입니다.
	 * @details :
	 * 		1. Ability commit
	 * 		2. 1 / 2 / 3타에 대응하는 Montage 태그 초기화
	 * 		3. 입력 버퍼 / 콤보 윈도우 상태 초기화
	 * 		4. 현재 ComboIndex 몽타주 재생
*/
void UMetropiaMeleeAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                        const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                        const FGameplayEventData* TriggerEventData)
{
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Melee][Activate] begin ability=%s class=%s avatar=%s authoritative=%s comboTagCount=%d currentCombo=%d startupInput=%s priority=%d"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *GetNameSafe(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr),
		// *MetropiaMeleeAttackTags::BoolString(ActorInfo && ActorInfo->AvatarActor.IsValid() && ActorInfo->AvatarActor->HasAuthority()),
		// ComboMontageTags.Num(),
		// CurrentComboIndex,
		// *MetropiaMeleeAttackTags::TagString(StartupInputTag),
		// InputActivationPriority);

	if (!IsEquippedWeapon())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][Activate] no melee weapon, ending ability"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][Activate] CommitAbility failed"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][Activate] CommitAbility succeeded"));

	if (ComboMontageTags.Num() == 0)
	{
		const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
		ComboMontageTags = {
			MetropiaMeleeAttackTags::ResolveTag(GameplayTags.Montage_Attack_1, TEXT("Montage.Attack.1")),
			MetropiaMeleeAttackTags::ResolveTag(GameplayTags.Montage_Attack_2, TEXT("Montage.Attack.2")),
			MetropiaMeleeAttackTags::ResolveTag(GameplayTags.Montage_Attack_3, TEXT("Montage.Attack.3"))
		};
		ComboMontageTags.RemoveAll([](const FGameplayTag& Tag) { return !Tag.IsValid(); });
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][Activate] initialized combo montage tags count=%d"), ComboMontageTags.Num());
	}

	if (ComboMontageTags.Num() == 0)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Melee][Activate] Combo montage tags are not initialized"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (CurrentComboIndex >= ComboMontageTags.Num())
	{
		CurrentComboIndex = 0;
	}

	bComboInputBuffered = false;
	bCanQueueNextCombo = false;
	bComboWindowExpired = false;

	if (UMetropiaAbilitySystemComponent* MetropiaASC = Cast<UMetropiaAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo()))
	{
		bComboInputBuffered = MetropiaASC->ConsumePendingMeleeComboInput(CurrentSpecHandle);
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][Activate] play combo montage buffered=%s comboIndex=%d"), *MetropiaMeleeAttackTags::BoolString(bComboInputBuffered), CurrentComboIndex);

	PlayComboMontage();
}

void UMetropiaMeleeAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Melee][EndAbility] ability=%s class=%s replicate=%s cancelled=%s comboIndex=%d buffered=%s canQueue=%s expired=%s"),
		// *GetNameSafe(this),
		// *GetNameSafe(GetClass()),
		// *MetropiaMeleeAttackTags::BoolString(bReplicateEndAbility),
		// *MetropiaMeleeAttackTags::BoolString(bWasCancelled),
		// CurrentComboIndex,
		// *MetropiaMeleeAttackTags::BoolString(bComboInputBuffered),
		// *MetropiaMeleeAttackTags::BoolString(bCanQueueNextCombo),
		// *MetropiaMeleeAttackTags::BoolString(bComboWindowExpired));
	UnbindMontageDelegates();
	ClearComboWindowTimers();

	if (UMetropiaAbilitySystemComponent* MetropiaASC = Cast<UMetropiaAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo()))
	{
		MetropiaASC->ClearPendingMeleeComboInput(CurrentSpecHandle);
	}

	ResetCombo();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaMeleeAttack::InputPressed(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][InputPressed] ability=%s active=%s comboIndex=%d"), *GetNameSafe(this), *MetropiaMeleeAttackTags::BoolString(IsActive()), CurrentComboIndex);
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);
	HandleComboInput();
}

bool UMetropiaMeleeAttack::CanBufferComboInput() const
{
	return CurrentComboIndex + 1 < ComboMontageTags.Num() && !bComboWindowExpired;
}

void UMetropiaMeleeAttack::HandleComboInput()
{
	if (!CanBufferComboInput())
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][ComboInput] cannot buffer combo currentCombo=%d tagCount=%d expired=%s"), CurrentComboIndex, ComboMontageTags.Num(), *MetropiaMeleeAttackTags::BoolString(bComboWindowExpired));
		return;
	}

	bComboInputBuffered = true;
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][ComboInput] buffered canQueue=%s currentCombo=%d"), *MetropiaMeleeAttackTags::BoolString(bCanQueueNextCombo), CurrentComboIndex);

	if (bCanQueueNextCombo)
	{
		AdvanceComboOrEnd();
	}
}

bool UMetropiaMeleeAttack::IsEquippedWeapon()
{
	const bool bIsEquippedWeapon = HasEquippedMeleeWeapon(GetCurrentActorInfo());
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][IsEquippedWeapon] result=%s"), *MetropiaMeleeAttackTags::BoolString(bIsEquippedWeapon));
	return bIsEquippedWeapon;
}

bool UMetropiaMeleeAttack::HasEquippedMeleeWeapon(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	if (!IsValid(InventoryComponent))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] inventory is null"));
		return false;
	}

	const FGameplayTag WeaponItemType = FGameplayTag::RequestGameplayTag(FName(TEXT("GameItems.Equipment.Weapons")), false);
	if (!WeaponItemType.IsValid())
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] weapon item type tag is invalid"));
		return false;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] inventory=%s equippedCount=%d weaponTag=%s"), *GetNameSafe(InventoryComponent), InventoryComponent->GetEquippedItems().Num(), *WeaponItemType.ToString());
	bool bHasMeleeWeapon = false;
	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] skip invalid equipped item"));
			continue;
		}

		const FInv_ItemManifest& ItemManifest = EquippedItem->GetItemManifest();
		const FInv_WeaponAmmoFragment* AmmoFragment = ItemManifest.GetFragmentOfType<FInv_WeaponAmmoFragment>();
		// UE_LOG(
			// LogGameplayTags,
			// Warning,
			// TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] inspect item=%s itemType=%s hasAmmoFragment=%s rangedFragmentValid=%s"),
			// *GetNameSafe(EquippedItem),
			// *MetropiaMeleeAttackTags::TagString(ItemManifest.GetItemType()),
			// *MetropiaMeleeAttackTags::BoolString(AmmoFragment != nullptr),
			// *MetropiaMeleeAttackTags::BoolString(AmmoFragment && AmmoFragment->IsValidRangedWeapon()));
		if (AmmoFragment && AmmoFragment->IsValidRangedWeapon())
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] ranged weapon fragment found, melee=false item=%s ammoType=%s cost=%d"), *GetNameSafe(EquippedItem), *MetropiaMeleeAttackTags::TagString(AmmoFragment->GetAmmoItemType()), AmmoFragment->GetAmmoCostPerShot());
			return false;
		}

		if (ItemManifest.GetItemType().MatchesTag(WeaponItemType))
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] item type matches weapon tag item=%s"), *GetNameSafe(EquippedItem));
			bHasMeleeWeapon = true;
			continue;
		}

		if (const FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfType<FInv_EquipmentFragment>())
		{
			// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] equipmentType=%s item=%s"), *MetropiaMeleeAttackTags::TagString(EquipmentFragment->GetEquipmentType()), *GetNameSafe(EquippedItem));
			if (EquipmentFragment->GetEquipmentType().MatchesTag(WeaponItemType))
			{
				// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] equipment type matches weapon tag item=%s"), *GetNameSafe(EquippedItem));
				bHasMeleeWeapon = true;
			}
		}
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][HasEquippedMeleeWeapon] result=%s"), *MetropiaMeleeAttackTags::BoolString(bHasMeleeWeapon));
	return bHasMeleeWeapon;
}

/**
	 * @brief : 현재 콤보 단계의 애님 몽타주를 실제로 재생합니다
	 * @details :
	 * 		1. CombatInterface에서 Montage.Attack.N 에 해당하는 몽타주를 찾습니다
	 * 		2. AnimInstance->Montage_Play로 재생합니다
	 * 		3. 종료 delegate와 ComboBegin / ComboEnd 처리 delegate를 연결합니다
	 * 		4. Notify 시점 기반으로 콤보 윈도우를 예약합니다
*/
void UMetropiaMeleeAttack::PlayComboMontage()
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] begin comboIndex=%d tagCount=%d"), CurrentComboIndex, ComboMontageTags.Num());

	AActor* Avatar = GetAvatarActorFromActorInfo();
	ACharacter* Character = Cast<ACharacter>(Avatar);
	if (!Avatar || !Character || !Avatar->Implements<UMetropiaCombatInterface>())
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Melee][PlayComboMontage] invalid avatar or combat interface avatar=%s character=%s"), *GetNameSafe(Avatar), *GetNameSafe(Character));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (!ComboMontageTags.IsValidIndex(CurrentComboIndex))
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Melee][PlayComboMontage] invalid combo index=%d tagCount=%d"), CurrentComboIndex, ComboMontageTags.Num());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	const FGameplayTag MontageTag = ComboMontageTags[CurrentComboIndex];
	const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(Avatar, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] montage found tag=%s montage=%s socketTag=%s"), *MontageTag.ToString(), *GetNameSafe(MontageTagContainer.Montage), *MetropiaMeleeAttackTags::TagString(MontageTagContainer.SocketTag));

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Melee][PlayComboMontage] AnimInstance is null mesh=%s"), *GetNameSafe(Character->GetMesh()));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(Character);
	if (MetropiaCharacter && MetropiaCharacter->HasAuthority() && !MetropiaCharacter->CanServerStartComboAttack(MontageTag))
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] server rejected combo start tag=%s character=%s"), *MontageTag.ToString(), *GetNameSafe(MetropiaCharacter));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	UnbindMontageDelegates();
	ClearComboWindowTimers();

	const float PlayResult = AnimInstance->Montage_Play(MontageTagContainer.Montage);
	if (PlayResult <= 0.f)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] Montage_Play failed montage=%s result=%f"), *GetNameSafe(MontageTagContainer.Montage), PlayResult);
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] Montage_Play succeeded montage=%s result=%f"), *GetNameSafe(MontageTagContainer.Montage), PlayResult);

	CurrentAnimInstance = AnimInstance;
	CurrentMontage = MontageTagContainer.Montage;
	if (FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageTagContainer.Montage))
	{
		CurrentMontageInstanceID = MontageInstance->GetInstanceID();
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][PlayComboMontage] active montage instance id=%d"), CurrentMontageInstanceID);
	}
	else
	{
		UE_LOG(LogGameplayTags, Error, TEXT("[MetropiaGAS][Melee][PlayComboMontage] active montage instance not found montage=%s"), *GetNameSafe(MontageTagContainer.Montage));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::OnAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, MontageTagContainer.Montage);
	BindMontageDelegates(AnimInstance);
	ScheduleComboWindow(MontageTagContainer.Montage);

	if (MetropiaCharacter && MetropiaCharacter->HasAuthority())
	{
		MetropiaCharacter->BroadcastComboAttackMontage(MontageTagContainer.Montage, MontageTag);
	}

	bCanQueueNextCombo = false;
	bComboWindowExpired = false;
}

/**
	 * @brief : 현재 타격이 끝났을 때 combo state를 정리합니다
	 * @details :
	 * 		지금 구조에서는 ComboBegin ~ ComboEnd 입력이면 이미 즉시 다음 타로 넘어가므로,
	 * 		여기서는 자연 종료 시 ability 종료만 담당합니다
*/
void UMetropiaMeleeAttack::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][MontageEnded] montage=%s interrupted=%s buffered=%s comboIndex=%d"), *GetNameSafe(Montage), *MetropiaMeleeAttackTags::BoolString(bInterrupted), *MetropiaMeleeAttackTags::BoolString(bComboInputBuffered), CurrentComboIndex);

	UnbindMontageDelegates();
	ClearComboWindowTimers();

	if (bInterrupted)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (bComboInputBuffered && CurrentComboIndex + 1 < ComboMontageTags.Num())
	{
		++CurrentComboIndex;
		bComboInputBuffered = false;
		PlayComboMontage();
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

/**
 *	@brief : 애님 Notify 타이밍에 근접 공격의 실제 히트 판정을 수행합니다
 *	@details :
 *				1. 데미지는 서버에서만 확정해야 하므로 Avatar가 Authority일 때만 검사합니다
 *				2. 현재 콤보 몽타주에 소켓 태그가 있으면 그 소켓 위치를 중심으로 판정합니다
 *				3. 소켓이 없으면 캐릭터 앞쪽 위치를 기본 판정 중심으로 사용합니다
 *				4. 자기 자신, 중복 대상, 죽은 대상, ASC가 없는 대상은 데미지 적용에서 제외합니다
 */
void UMetropiaMeleeAttack::PerformHitCheck()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World || !Avatar->HasAuthority() || !Avatar->Implements<UMetropiaCombatInterface>())
	{
		return;
	}

	FVector HitOrigin = Avatar->GetActorLocation() + Avatar->GetActorForwardVector() * AttackRange;
	if (ComboMontageTags.IsValidIndex(CurrentComboIndex))
	{
		const FGameplayTag MontageTag = ComboMontageTags[CurrentComboIndex];
		const FMontageTagContainer MontageTagContainer = IMetropiaCombatInterface::Execute_GetMontageTagContainersByTag(Avatar, MontageTag);
		if (MontageTagContainer.SocketTag.IsValid())
		{
			HitOrigin = IMetropiaCombatInterface::Execute_GetCombatSocketLocation(Avatar, MontageTagContainer.SocketTag);
		}
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaMeleeHitCheck), false);
	QueryParams.AddIgnoredActor(Avatar);

	const FCollisionShape HitShape = FCollisionShape::MakeCapsule(AttackRadius, AttackHalfHeight);
	if (!World->OverlapMultiByObjectType(Overlaps, HitOrigin, FQuat::Identity, ObjectQueryParams, HitShape, QueryParams))
	{
		return;
	}

	// 이 로그가 0이면 충돌 자체가 안 잡히는 것
	// UE_LOG(LogTemp, Warning, TEXT("Overlap count: %d"), Overlaps.Num());

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!HitActor || HitActor == Avatar || DamagedActors.Contains(HitActor))
		{
			continue;
		}

		if (!HitActor->Implements<UMetropiaCombatInterface>() || IMetropiaCombatInterface::Execute_IsDead(HitActor))
		{
			continue;
		}

		if (!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor))
		{
			continue;
		}

		// 이 로그가 안 찍히면 HitActor 필터에서 걸리는 것
		// UE_LOG(LogTemp, Warning, TEXT("Hit actor: %s"), *HitActor->GetName());

		DamagedActors.Add(HitActor);
		CallDamage(HitActor);
	}
}

void UMetropiaMeleeAttack::OnMontageNotifyBeginReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	// UE_LOG(
		// LogGameplayTags,
		// Warning,
		// TEXT("[MetropiaGAS][Melee][NotifyBegin] notify=%s payloadInstance=%d expectedInstance=%d currentMontage=%s"),
		// *NotifyName.ToString(),
		// BranchingPointNotifyPayload.MontageInstanceID,
		// CurrentMontageInstanceID,
		// *GetNameSafe(CurrentMontage.Get()));

	// ComboBegin Notify를 받으면 다음 타 입력 가능 상태로 바꿉니다
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][NotifyBegin] ignored invalid notify instance"));
		return;
	}

	if (NotifyName == MetropiaMeleeAttackTags::ComboBeginNotifyName || NotifyName == MetropiaMeleeAttackTags::ComboWindowNotifyName)
	{
		OpenComboWindow();
		return;
	}

	if (NotifyName == MetropiaMeleeAttackTags::ComboEndNotifyName)
	{
		CloseComboWindow();
		return;
	}

	//몽타주에 심어둔 HitCheck Notify 시점에만 실제 데미지 판정을 실행합니다
	//애니메이션 타격 프레임과 게임 판정 프레임을 맞추기 위한 처리입니다
	if (NotifyName == MetropiaMeleeAttackTags::HitCheckNotifyName)
	{
		PerformHitCheck();
	}
}

void UMetropiaMeleeAttack::OnMontageNotifyEndReceived(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointNotifyPayload)
{
	// ComboEnd Notify가 끝나면 더 이상 다음 타 입력을 받지 않습니다
	if (!IsNotifyValid(BranchingPointNotifyPayload))
	{
		return;
	}

	if (NotifyName == MetropiaMeleeAttackTags::ComboWindowNotifyName || NotifyName == MetropiaMeleeAttackTags::ComboEndNotifyName)
	{
		CloseComboWindow();
	}
}

void UMetropiaMeleeAttack::OpenComboWindow()
{
	bCanQueueNextCombo = true;
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][ComboWindow] open comboIndex=%d buffered=%s"), CurrentComboIndex, *MetropiaMeleeAttackTags::BoolString(bComboInputBuffered));

	if (bComboInputBuffered && CurrentComboIndex + 1 < ComboMontageTags.Num())
	{
		AdvanceComboOrEnd();
	}
}

void UMetropiaMeleeAttack::CloseComboWindow()
{
	bCanQueueNextCombo = false;
	bComboWindowExpired = true;
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][ComboWindow] close comboIndex=%d"), CurrentComboIndex);
}

/**
	 * @brief : 현재 타격을 끊고 다음 콤보 몽타주로 즉시 전환합니다
	 * @details :
	 * 1. 현재 몽타주의 End delegate를 비워 조기 종료 시 ability가 끝나지 않게 합니다
	 * 2. 현재 몽타주를 즉시 멈춥니다
	 * 3. ComboIndex를 올린 뒤 다음 몽타주를 바로 재생합니다
*/
void UMetropiaMeleeAttack::AdvanceComboOrEnd()
{
	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][AdvanceCombo] begin comboIndex=%d tagCount=%d"), CurrentComboIndex, ComboMontageTags.Num());

	if (CurrentComboIndex + 1 < ComboMontageTags.Num())
	{
		if (UAnimInstance* AnimInstance = CurrentAnimInstance.Get())
		{
			if (UAnimMontage* Montage = CurrentMontage.Get())
			{
				FOnMontageEnded EmptyDelegate;
				AnimInstance->Montage_SetEndDelegate(EmptyDelegate, Montage);
				AnimInstance->Montage_Stop(0.f, Montage);
			}
		}

		++CurrentComboIndex;
		bComboInputBuffered = false;
		bCanQueueNextCombo = false;
		PlayComboMontage();
		return;
	}

	// UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][Melee][AdvanceCombo] no next combo"));
}

bool UMetropiaMeleeAttack::IsNotifyValid(const FBranchingPointNotifyPayload& BranchingPointNotifyPayload) const
{
	return CurrentMontage.IsValid() &&
		CurrentMontageInstanceID != INDEX_NONE &&
		BranchingPointNotifyPayload.MontageInstanceID == CurrentMontageInstanceID;
}

void UMetropiaMeleeAttack::BindMontageDelegates(UAnimInstance* AnimInstance)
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

void UMetropiaMeleeAttack::UnbindMontageDelegates()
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

/**
	 * @brief : 몽타주 안의 ComboBegin / ComboEnd 위치를 읽어 콤보 윈도우를 예약합니다
	 * @details : 에셋에 일반 Anim Notify가 섞여 있어도 같은 시점 데이터를 재사용할 수 있게 둡니다
*/
void UMetropiaMeleeAttack::ScheduleComboWindow(UAnimMontage* Montage)
{

	ClearComboWindowTimers();

	if (!Montage)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	float ComboBeginTime = 0.f;
	if (MetropiaMeleeAttackTags::TryGetNotifyTriggerTime(Montage, MetropiaMeleeAttackTags::ComboBeginNotifyName, ComboBeginTime))
	{
		World->GetTimerManager().SetTimer(
			ComboWindowOpenTimerHandle,
			this,
			&ThisClass::OpenComboWindow,
			FMath::Max(ComboBeginTime, MetropiaMeleeAttackTags::ComboWindowTimeTolerance),
			false);
	}

	float ComboEndTime = 0.f;
	if (MetropiaMeleeAttackTags::TryGetNotifyTriggerTime(Montage, MetropiaMeleeAttackTags::ComboEndNotifyName, ComboEndTime))
	{
		World->GetTimerManager().SetTimer(
			ComboWindowCloseTimerHandle,
			this,
			&ThisClass::CloseComboWindow,
			FMath::Max(ComboEndTime, MetropiaMeleeAttackTags::ComboWindowTimeTolerance),
			false);
	}
}

void UMetropiaMeleeAttack::ClearComboWindowTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ComboWindowOpenTimerHandle);
		World->GetTimerManager().ClearTimer(ComboWindowCloseTimerHandle);
	}
}

void UMetropiaMeleeAttack::ResetCombo()
{
	CurrentComboIndex = 0;
	bComboInputBuffered = false;
	bCanQueueNextCombo = false;
	bComboWindowExpired = false;
}
