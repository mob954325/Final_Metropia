#include "MetropiaGrenadeAbility.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_GameItems_Consumables_Grenade, "GameItems.Consumables.Grenade", "수류탄 아이템 BP_Granade. Q 수류탄 1회에 1개 소모 (KAN-876)");

UMetropiaGrenadeAbility::UMetropiaGrenadeAbility()
{
	// 부모(UMetropiaEnemySkillAttack)가 3번 키로 잡아 두므로 Q로 바꾼다. ( 261002 : KAN-865, 원래 4번 )
	StartupInputTag = FMetropiaGameplayTags::Get().InputTag_Q;
	AttackMontageTag = FGameplayTag::RequestGameplayTag(TEXT("Montage.Skill.Grenade"), false);
	GrenadeItemType = TAG_GameItems_Consumables_Grenade;

	// ( 261109 : KAN-1194 ) 피격 시 AMetropiaCharacter::OnHit이 어빌리티를 일괄 취소하는데, 그러면
	// 수류탄은 이미 줄었고 몽타주·폭발 이펙트는 계속 나오는데 판정 노티파이만 끊겨 데미지가 안 들어간다.
	// 몬스터에게 둘러싸여 던지는 동안 맞으면 항상 이렇게 됐다. 그래서 수류탄은 피격으로 취소되지 않게 한다.
	// CancelAbilities()는 AssetTags로 제외 대상을 찾으므로 여기에 단다. (KAN-364 장전과 같은 방식)
	SetAssetTags(FGameplayTagContainer(FMetropiaGameplayTags::Get().State_SkillCasting));

	// AM_Byori_Granade에는 발밑 내려찍기(HitCheck)가 없고, 전방 폭발 하나만 있다.
	FMetropiaSkillHitCheck Explosion;
	Explosion.NotifyName = TEXT("HitCheck_Explosion01");
	Explosion.Radius = 120.f;
	Explosion.ForwardOffset = 180.f;
	AdditionalHitChecks.Add(Explosion);

	// 폭발에 맞은 적은 공중으로 뜬다. 처치하면 RPG만큼 세게 날려 보낸다. ( 260929 : KAN-799 )
	AirKnockBack.bEnabled = true;
	SkillKnockBackPower = 30000.f;
}

bool UMetropiaGrenadeAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// 수류탄이 없으면 Q를 눌러도 아무 일도 일어나지 않는다. ( KAN-876 )
	if (!GrenadeItemType.IsValid())
	{
		return true;
	}

	const UInv_InventoryComponent* Inventory = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	return IsValid(Inventory) && Inventory->HasItemByType(GrenadeItemType, GrenadeItemCost);
}

void UMetropiaGrenadeAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// 몽타주를 못 찾는 등으로 부모가 바로 끝냈으면 던진 게 아니므로 줄이지 않는다.
	// 개수는 서버에서만 줄인다. 인벤토리가 복제되므로 클라이언트 UI도 따라 바뀐다.
	if (!IsActive() || !GrenadeItemType.IsValid() || !HasAuthority(&ActivationInfo))
	{
		return;
	}

	UInv_InventoryComponent* Inventory = GetOwnerInventoryComponentFromActorInfo(ActorInfo);
	if (!IsValid(Inventory))
	{
		return;
	}

	for (int32 Index = 0; Index < GrenadeItemCost; ++Index)
	{
		UInv_InventoryItem* GrenadeItem = Inventory->FindFirstItemByType(GrenadeItemType);
		if (!IsValid(GrenadeItem))
		{
			break;
		}

		// 스택을 하나 줄이고, 0이 되면 칸을 비운다. 포션을 마실 때와 같은 경로다.
		Inventory->Server_ConsumeItem(GrenadeItem);
	}
}
