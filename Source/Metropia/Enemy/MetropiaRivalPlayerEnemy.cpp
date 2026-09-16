#include "MetropiaRivalPlayerEnemy.h"

#include "Components/SkeletalMeshComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/AI/MetropiaRivalEnemyAIController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyMapMoverComponent.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Net/UnrealNetwork.h"

class AMetropiaRivalEnemyAIController;

namespace MetropiaRivalPlayerEnemyWeapon
{
	const FName DefaultWeaponSocketName(TEXT("WeaponHandSocket"));
}

AMetropiaRivalPlayerEnemy::AMetropiaRivalPlayerEnemy()
{
	mapMoverComponent = CreateDefaultSubobject<UMetropiaEnemyMapMoverComponent>(TEXT("MapMoverComponent"));
	weaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	weaponMesh->SetupAttachment(GetMesh(), TEXT("WeaponHandSocket"));
	weaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	weaponMesh->SetIsReplicated(true);
	weaponMesh->SetHiddenInGame(true);
	
	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(weaponMesh);
	}
	
	bReplicates = true;
}

void AMetropiaRivalPlayerEnemy::BeginPlay()
{
	Super::BeginPlay();

	if (CombatComponent)
	{
		CombatComponent->SetWeaponComponent(weaponMesh);
	}

	if (IsValid(InventoryComponent))
	{
		InventoryComponent->OnItemEquipped.AddUniqueDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
		InventoryComponent->OnItemUnequipped.AddUniqueDynamic(this, &ThisClass::HandleInventoryEquipmentChanged);
	}
	
	FindWeaponAndEquip();
}

void AMetropiaRivalPlayerEnemy::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, EquippedWeaponVisualState);
}

void AMetropiaRivalPlayerEnemy::Die_Implementation(AActor* SourceActor)
{
	Super::Die_Implementation(SourceActor);
	
	// 무기나 등등 초기화할 거 추가하기
}

void AMetropiaRivalPlayerEnemy::OnNoiseDetected_Implementation(ENoiseType noiseType, const FSubwayLocationData& emitLocation)
{
	if (!HasAuthority())
	{
		return;
	}
	
	UE_LOG(LogTemp, Warning, TEXT("OnNoiseDetected_Implementation : Noise Detected from ENEMY !!!! %s"), *GetName());
	
	AMetropiaRivalEnemyAIController* enemyAIController = GetController<AMetropiaRivalEnemyAIController>();
	
	if (!enemyAIController)
	{
		return;		
	}
	
	enemyAIController->SetNodeMoveState(ENodeMoveState::Investigate); // 적은 소리를 탐지사면 탐색모드로 간다.
	enemyAIController->SetNoiseMoveTarget(emitLocation);			  // 탐색할 배열 저장
}

void AMetropiaRivalPlayerEnemy::HandleInventoryEquipmentChanged(UInv_InventoryItem* Item)
{
	RefreshEquippedWeaponVisual();
}

void AMetropiaRivalPlayerEnemy::RefreshEquippedWeaponVisual()
{
	if (!IsValid(InventoryComponent))
	{
		ClearEquippedWeaponMesh();
		return;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		const FInv_WeaponMeshFragment* WeaponMeshFragment =
			EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponMeshFragment>();

		if (WeaponMeshFragment && WeaponMeshFragment->HasValidWeaponMesh())
		{
			SetEquippedWeaponMesh(
				WeaponMeshFragment->GetWeaponMesh(),
				WeaponMeshFragment->GetAttachSocketName(),
				WeaponMeshFragment->GetRelativeTransform());
			return;
		}
	}

	ClearEquippedWeaponMesh();
}

void AMetropiaRivalPlayerEnemy::SetEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, FTransform RelativeTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	EquippedWeaponVisualState.WeaponMesh = InWeaponMesh;
	EquippedWeaponVisualState.AttachSocketName = AttachSocketName.IsNone()
		? MetropiaRivalPlayerEnemyWeapon::DefaultWeaponSocketName
		: AttachSocketName;
	EquippedWeaponVisualState.RelativeTransform = RelativeTransform;
	EquippedWeaponVisualState.bHasWeaponMesh = IsValid(InWeaponMesh);

	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.WeaponMesh,
		EquippedWeaponVisualState.AttachSocketName,
		EquippedWeaponVisualState.RelativeTransform);
	ForceNetUpdate();
}

void AMetropiaRivalPlayerEnemy::ClearEquippedWeaponMesh()
{
	if (!HasAuthority())
	{
		return;
	}

	EquippedWeaponVisualState.WeaponMesh = nullptr;
	EquippedWeaponVisualState.AttachSocketName = MetropiaRivalPlayerEnemyWeapon::DefaultWeaponSocketName;
	EquippedWeaponVisualState.RelativeTransform = FTransform::Identity;
	EquippedWeaponVisualState.bHasWeaponMesh = false;

	ApplyEquippedWeaponMesh(nullptr, EquippedWeaponVisualState.AttachSocketName, EquippedWeaponVisualState.RelativeTransform);
	ForceNetUpdate();
}

void AMetropiaRivalPlayerEnemy::ApplyEquippedWeaponMesh(USkeletalMesh* InWeaponMesh, FName AttachSocketName, const FTransform& RelativeTransform)
{
	if (!IsValid(weaponMesh))
	{
		return;
	}

	const bool bHasWeaponMesh = IsValid(InWeaponMesh);
	const FName SocketName = AttachSocketName.IsNone() ? MetropiaRivalPlayerEnemyWeapon::DefaultWeaponSocketName : AttachSocketName;

	weaponMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	weaponMesh->SetSkeletalMesh(InWeaponMesh);
	weaponMesh->SetRelativeTransform(RelativeTransform);
	weaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	weaponMesh->SetVisibility(bHasWeaponMesh, true);
	weaponMesh->SetHiddenInGame(!bHasWeaponMesh, true);
}

void AMetropiaRivalPlayerEnemy::OnRep_EquippedWeaponVisualState()
{
	ApplyEquippedWeaponMesh(
		EquippedWeaponVisualState.bHasWeaponMesh ? EquippedWeaponVisualState.WeaponMesh : nullptr,
		EquippedWeaponVisualState.AttachSocketName,
		EquippedWeaponVisualState.RelativeTransform);
}

/**
 * @brief 인벤토리 중 첫번째의 장비를 장착하는 함수
 * @author 이성호
 */
void AMetropiaRivalPlayerEnemy::FindWeaponAndEquip()
{
	if (!HasAuthority() || !IsValid(InventoryComponent))
	{
		return;
	}

	for (UInv_InventoryItem* Item : InventoryComponent->GetAllItems())
	{
		if (!IsValid(Item))
		{
			continue;
		}

		const FInv_ItemManifest& ItemManifest = Item->GetItemManifest();
		const FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfType<FInv_EquipmentFragment>();
		const FInv_WeaponMeshFragment* WeaponMeshFragment = ItemManifest.GetFragmentOfType<FInv_WeaponMeshFragment>();
		if (EquipmentFragment && WeaponMeshFragment && WeaponMeshFragment->HasValidWeaponMesh())
		{
			InventoryComponent->Server_EquipSlotClicked(Item, nullptr);
			RefreshEquippedWeaponVisual();
			return;
		}
	}

	ClearEquippedWeaponMesh();
}
