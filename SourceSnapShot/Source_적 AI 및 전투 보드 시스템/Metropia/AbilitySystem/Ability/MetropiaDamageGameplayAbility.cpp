/**
 * @class : Ability에서 데미지를 관리하는 UMetropiaDamageGameplayAbility 클래스입니다
 * @authors : 이창진
 */


#include "Metropia/AbilitySystem/Ability/MetropiaDamageGameplayAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/DataTable.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Metropia.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "VisualLogger/VisualLogger.h"

namespace
{
	const TCHAR* DefaultItemCatalogDataTablePath = TEXT("/Game/Blueprints/DT_ItemCatalog.DT_ItemCatalog");
}

UMetropiaDamageGameplayAbility::UMetropiaDamageGameplayAbility()
{
	static ConstructorHelpers::FObjectFinder<UDataTable> ItemCatalogDataTableFinder(DefaultItemCatalogDataTablePath);
	if (ItemCatalogDataTableFinder.Succeeded())
	{
		ItemCatalogDataTable = ItemCatalogDataTableFinder.Object;
	}
}

/**
 *	@brief : 데미지 이펙트 스펙을 만들고, 거기에 실제 데미지 값을 넣은 뒤, 대상에게 적용하는 함수
 *	@details
 *		FGameplayEffectSpecHandle					:	실행용 효과 데이터 핸들. 데미지가 적용되기 직전의 실제 스펙. 레벨, SetByCaller 값, Context 등이 담김
 *		MakeOutgoingGameplayEffectSpec()			:	UGameplayEffec로부터 Spec을 만드는 함수
 *		AssignTagSetByCallerMagnitude()				:	Spec안에 SetByCaller 값을 넣는 함수. Effect 안에서 나중에 읽을 데미지 값을 주입하는 함수
 *		GetAbilitySystemComponentFromActorInfo()	:	현재 이 Ability를 실행 중인 주체의 AbilitySystemComponent를 가져오는 함수. 누가 이 능력을 쓰고 있는지.
 *		ApplyGameplayEffectSpecToTarget()			:	만들어 둔 Spec을 대상(Target)의 AbilitySystemComponent에 실제 적용하는 함수. 준비해둔 효과를 진짜로 대상에게 먹이는 함수
 *		SetByCaller								:	GE_Damage 안의 SetByCaller Tag와 DamageTag가 같아야 실제 데미지 값이 Effect로 전달됩니다
 */
void UMetropiaDamageGameplayAbility::CallDamage(AActor* TargetActor)
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	// DamageEffectClass가 null이면 BP에서 안 넣은 것
	if (!TargetActor || !DamageEffectClass)
	{
		UE_VLOG_UELOG(AvatarActor, LogMetropiaCombat, Error, TEXT("CallDamage 실패: TargetActor=%s, DamageEffectClass=%s"),
			*GetNameSafe(TargetActor), *GetNameSafe(DamageEffectClass));
		return;
	}

	UAbilitySystemComponent* SourceAbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetAbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!SourceAbilitySystemComponent || !TargetAbilitySystemComponent)
	{
		return;
	}

	FGameplayEffectSpecHandle DamageSpecHandle = MakeOutgoingGameplayEffectSpec(DamageEffectClass, GetAbilityLevel());
	if (!DamageSpecHandle.IsValid())
	{
		return;
	}
	const float ScaledDamage = GetResolvedDamage();

	// 데미지 값이 0이면 Damage 프로퍼티가 BP에서 안 세팅된 것
	UE_VLOG_UELOG(AvatarActor, LogMetropiaCombat, Log, TEXT("CallDamage: Tag=%s, Target=%s, Damage=%f"),
		*DamageTag.ToString(), *GetNameSafe(TargetActor), ScaledDamage);

	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(DamageSpecHandle, DamageTag, ScaledDamage);
	SourceAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(
		*DamageSpecHandle.Data.Get(),
		TargetAbilitySystemComponent);
}

FDamageEffectParams UMetropiaDamageGameplayAbility::MakeDamageEffectParamsFromClassDefaults(AActor* TargetActor, bool bOverridePitch, float PitchOverride) const
{
	FDamageEffectParams DamageEffectParams;
	DamageEffectParams.WorldContextObject = GetAvatarActorFromActorInfo();
	DamageEffectParams.DamageGameplayEffectClass = DamageEffectClass;
	DamageEffectParams.SourceAbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	DamageEffectParams.AbilityLevel = GetAbilityLevel();
	DamageEffectParams.DamageType = DamageTag;
	DamageEffectParams.BaseDamage = GetResolvedDamage();

	if (IsValid(TargetActor))
	{
		FRotator Rotation = (TargetActor->GetActorLocation() - GetAvatarActorFromActorInfo()->GetActorLocation()).Rotation();
		if (bOverridePitch) Rotation.Pitch = PitchOverride;
		const FVector ToTarget = Rotation.Vector();
		/**
		 * TODO 여기에 넉백 방향, 충격파 방향, 흔들림 방향 등의 로직을 추가할 것. 이 함수에 파라미터도 추가해서 해야함
		 */
	}

	/**
	 * @brief : if (bIsRadialDamage)
	 * @details :
	 * {
	 * 		DamageEffectParams.bIsRadialDamage = bIsRadialDamage;
	 * 		DamageEffectParams.RadialDamageOrigin = InRadialDamageOrigin;
	 * 		DamageEffectParams.RadialDamageInnerRadius = RadialDamageInnerRadius;
	 * 		DamageEffectParams.RadialDamageOuterRadius = RadialDamageOuterRadius;
	 * }
	 */
	return DamageEffectParams;

}

float UMetropiaDamageGameplayAbility::GetResolvedDamage() const
{
	const float DefaultDamage = Damage.GetValueAtLevel(GetAbilityLevel());

	UDataTable* ItemCatalogTable = GetItemCatalogDataTable();
	if (!IsValid(ItemCatalogTable))
	{
		return DefaultDamage;
	}

	const UInv_InventoryComponent* InventoryComponent = GetOwnerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		return DefaultDamage;
	}

	const UInv_InventoryItem* EquippedWeapon = InventoryComponent->GetEquippedRangedWeapon();
	if (!IsValid(EquippedWeapon))
	{
		return DefaultDamage;
	}

	const FName ItemId = InventoryComponent->GetItemId(EquippedWeapon);
	if (ItemId.IsNone())
	{
		return DefaultDamage;
	}

	const FInv_ItemCatalogRow* ItemCatalogRow = ItemCatalogTable->FindRow<FInv_ItemCatalogRow>(
		ItemId,
		TEXT("UMetropiaDamageGameplayAbility::GetResolvedDamage"),
		false);

	if (ItemCatalogRow && ItemCatalogRow->AttackPower > 0.0f)
	{
		return ItemCatalogRow->AttackPower;
	}

	return DefaultDamage;
}

UDataTable* UMetropiaDamageGameplayAbility::GetItemCatalogDataTable() const
{
	if (IsValid(ItemCatalogDataTable))
	{
		return ItemCatalogDataTable;
	}

	static TWeakObjectPtr<UDataTable> CachedItemCatalogDataTable;
	if (CachedItemCatalogDataTable.IsValid())
	{
		return CachedItemCatalogDataTable.Get();
	}

	UDataTable* LoadedItemCatalogDataTable = LoadObject<UDataTable>(nullptr, DefaultItemCatalogDataTablePath);
	CachedItemCatalogDataTable = LoadedItemCatalogDataTable;
	return LoadedItemCatalogDataTable;
}
