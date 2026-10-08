#include "BusinessStorageController.h"

#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "ItemSubsystem/Inv_ItemSubsystem.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessCustomerWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"

UBusinessStorageController::UBusinessStorageController()
{
	PrimaryComponentTick.bCanEverTick = false;

}

void UBusinessStorageController::BeginPlay()
{
	Super::BeginPlay();

	// RowName별 아이템타입 캐싱
	RebuildItemRowCache();

	// 모든아이템 추가 (테스트용)
	AddAllItemTest(5);

	// ItemSubsystem의 아이템을 경영 인벤토리 저장소로 옮긴다. 2026-05-23 -창진
	ImportItemsFromItemSubsystem();

	// 전투 -> 경영의 아이템 흐름을 보여주기 위해 0개를 추가합니다. - 창진
	//AddAllItemTest(0);
}

// 아이템 추가 함수
// 리턴값으로 성공, 실패 구분한다.
bool UBusinessStorageController::AddItem(FName RowName, int32 ItemCount)
{
	if (!IsValidItemRequest(RowName, ItemCount))
	{
		return false;
	}

	const EBusinessItemType* ItemType = ItemTypeCacheMap.Find(RowName);
	if (!ItemType)
	{
		return false;
	}

	const int32 AddCount = FMath::Max(1, ItemCount);
	if (FBusinessItem* ExistingItem = ItemMap.Find(RowName))
	{
		ExistingItem->ItemCount += AddCount;
		BroadcastItemChanged(*ExistingItem);
		return true;
	}

	FBusinessItem NewItem;
	NewItem.RowName = RowName;
	NewItem.ItemType = *ItemType;
	NewItem.ItemCount = AddCount;

	ItemMap.Add(RowName, NewItem);
	BroadcastItemChanged(NewItem);
	return true;
}

// 아이템 제거 함수
// 리턴값으로 성공, 실패 구분한다.
bool UBusinessStorageController::RemoveItem(FName RowName, int32 ItemCount)
{
	if (RowName.IsNone() || ItemCount <= 0)
	{
		return false;
	}

	FBusinessItem* ExistingItem = ItemMap.Find(RowName);
	if (!ExistingItem)
	{
		return false;
	}

	const int32 RemoveCount = FMath::Max(1, ItemCount);
	ExistingItem->ItemCount -= RemoveCount;

	if (ExistingItem->ItemCount > 0)
	{
		BroadcastItemChanged(*ExistingItem);
		return true;
	}

	// 수량이 0이하가 되었으면 목록에서 지우고, 변경 알림 날림.
	// 복사본을 사용하여 안전하게함.
	FBusinessItem RemovedItem = *ExistingItem;
	RemovedItem.ItemCount = 0;
	ItemMap.Remove(RowName);
	BroadcastItemChanged(RemovedItem);
	return true;
}

bool UBusinessStorageController::HasItem(FName RowName) const
{
	return ItemMap.Contains(RowName);
}

int32 UBusinessStorageController::GetItemCount(FName RowName) const
{
	if (const FBusinessItem* ExistingItem = ItemMap.Find(RowName))
	{
		return ExistingItem->ItemCount;
	}

	return 0;
}

// 아이템 찾기
// 성공여부 반환값으로 확인, nodiscard로 널체크 안정성 높임
bool UBusinessStorageController::FindStoredItem(FName RowName, FBusinessItem& OutBusinessItem) const
{
	if (const FBusinessItem* ExistingItem = ItemMap.Find(RowName))
	{
		OutBusinessItem = *ExistingItem;
		return true;
	}

	OutBusinessItem = FBusinessItem();
	return false;
}

// 타입에 해당되는 모든아이템 찾기
void UBusinessStorageController::GetStoredItemsByType(EBusinessItemType ItemType, TArray<FBusinessItem>& OutBusinessItems) const
{
	OutBusinessItems.Reset();

	for (const auto& StoredItemPair : ItemMap)
	{
		if (StoredItemPair.Value.ItemType == ItemType)
		{
			OutBusinessItems.Add(StoredItemPair.Value);
		}
	}
}

// 타입에 해당하는 DataTable의 모든 RowName을 반환합니다.
void UBusinessStorageController::GetItemTableRowNamesByType(EBusinessItemType ItemType, TArray<FName>& OutRowNames) const
{
	OutRowNames.Reset();

	const TObjectPtr<UDataTable>* ItemDataTable = ItemTableMap.Find(TEnumAsByte<EBusinessItemType>(ItemType));
	if (!ItemDataTable || !ItemDataTable->Get())
	{
		return;
	}

	OutRowNames = (*ItemDataTable)->GetRowNames();
}

void UBusinessStorageController::GetPlayerInventoryItemWrappers(
	UInv_InventoryComponent* PlayerInventoryComponent,
	UObject* WrapperOuter,
	TArray<UBusinessItemWrapperBase*>& OutItemWrappers) const
{
	OutItemWrappers.Reset();

	if (!IsValid(PlayerInventoryComponent))
	{
		return;
	}

	TMap<FName, int32> ItemCountsByRowName;
	for (const UInv_InventoryItem* InventoryItem : PlayerInventoryComponent->GetAllItems())
	{
		if (!IsValid(InventoryItem))
		{
			continue;
		}

		const FInv_ItemBridgeFragment* BridgeFragment =
			InventoryItem->GetItemManifest().GetFragmentOfType<FInv_ItemBridgeFragment>();
		if (!BridgeFragment || BridgeFragment->GetExternalItemId().IsNone())
		{
			continue;
		}

		const int32 ItemCount = InventoryItem->IsStackable()
			? FMath::Max(0, InventoryItem->GetTotalStackCount())
			: 1;
		if (ItemCount <= 0)
		{
			continue;
		}

		ItemCountsByRowName.FindOrAdd(BridgeFragment->GetExternalItemId()) += ItemCount;
	}

	for (const TPair<FName, int32>& ItemCountPair : ItemCountsByRowName)
	{
		const EBusinessItemType* ItemType = ItemTypeCacheMap.Find(ItemCountPair.Key);
		if (!ItemType)
		{
			continue;
		}

		FBusinessItem BusinessItem;
		BusinessItem.RowName = ItemCountPair.Key;
		BusinessItem.ItemType = *ItemType;
		BusinessItem.ItemCount = ItemCountPair.Value;

		if (UBusinessItemWrapperBase* ItemWrapper = CreateBusinessItemWrapper(BusinessItem, WrapperOuter))
		{
			OutItemWrappers.Add(ItemWrapper);
		}
	}
}

// 모든 DataTable의 RowName을 캐싱하는 함수.
// 외부에서 아이템 타입을 넘기지 않아도 되게 하려고 만든것.
void UBusinessStorageController::RebuildItemRowCache()
{
	ItemTypeCacheMap.Empty();

	for (const TPair<TEnumAsByte<EBusinessItemType>, TObjectPtr<UDataTable>>& ItemClassPair : ItemTableMap)
	{
		const EBusinessItemType ItemType = ItemClassPair.Key.GetValue();
		const UDataTable* ItemDataTable = ItemClassPair.Value.Get();

		// 유효하지않은 타입, 테이블 스킵
		if (ItemType == BusinessItemType_End || !ItemDataTable)
		{
			continue;
		}

		for (const FName& RowName : ItemDataTable->GetRowNames())
		{
			if (RowName.IsNone())
			{
				continue;
			}

			if (ItemTypeCacheMap.Contains(RowName))
			{
				UE_LOG(LogTemp, Warning, TEXT("BusinessStorageController: duplicate item RowName '%s' is ignored."), *RowName.ToString());
				continue;
			}

			ItemTypeCacheMap.Add(RowName, ItemType);
		}
	}
}

// 데이터테이블에 존재하는 아이템인지 확인
bool UBusinessStorageController::IsValidItemRequest(FName RowName, int32 ItemCount) const
{
	if (RowName.IsNone() || ItemCount <= 0)
	{
		return false;
	}

	return ItemTypeCacheMap.Contains(RowName);
}

// 아이템 변경감지 브로드캐스팅 함수
void UBusinessStorageController::BroadcastItemChanged(const FBusinessItem& BusinessItem)
{
	OnBusinessItemChanged.Broadcast(BusinessItem);
}

UBusinessItemWrapperBase* UBusinessStorageController::CreateBusinessItemWrapper(
	const FBusinessItem& BusinessItem,
	UObject* WrapperOuter) const
{
	if (BusinessItem.RowName.IsNone() || BusinessItem.ItemCount <= 0)
	{
		return nullptr;
	}

	UObject* Outer = IsValid(WrapperOuter) ? WrapperOuter : const_cast<UBusinessStorageController*>(this);
	UBusinessItemWrapperBase* ItemWrapper = nullptr;

	switch (BusinessItem.ItemType)
	{
	case BusinessItemType_Ingredient:
		{
			FBusinessIngredientData IngredientData;
			if (!GetRowData<FBusinessIngredientData>(BusinessItem.RowName, IngredientData))
			{
				return nullptr;
			}

			UBusinessIngredientWrapper* IngredientWrapper = NewObject<UBusinessIngredientWrapper>(Outer);
			if (!IsValid(IngredientWrapper))
			{
				return nullptr;
			}

			IngredientWrapper->RowData = IngredientData;
			ItemWrapper = IngredientWrapper;
			break;
		}
	case BusinessItemType_Food:
		{
			FBusinessFoodData FoodData;
			if (!GetRowData<FBusinessFoodData>(BusinessItem.RowName, FoodData))
			{
				return nullptr;
			}

			UBusinessFoodWrapper* FoodWrapper = NewObject<UBusinessFoodWrapper>(Outer);
			if (!IsValid(FoodWrapper))
			{
				return nullptr;
			}

			FoodWrapper->RowData = FoodData;
			ItemWrapper = FoodWrapper;
			break;
		}
	case BusinessItemType_Customer:
		{
			FBusinessCustomerData CustomerData;
			if (!GetRowData<FBusinessCustomerData>(BusinessItem.RowName, CustomerData))
			{
				return nullptr;
			}

			UBusinessCustomerWrapper* CustomerWrapper = NewObject<UBusinessCustomerWrapper>(Outer);
			if (!IsValid(CustomerWrapper))
			{
				return nullptr;
			}

			CustomerWrapper->RowData = CustomerData;
			ItemWrapper = CustomerWrapper;
			break;
		}
	default:
		return nullptr;
	}

	ItemWrapper->SetItemRowName(BusinessItem.RowName);
	ItemWrapper->SetItemCategory(BusinessItem.ItemType);
	ItemWrapper->SetItemCount(BusinessItem.ItemCount);
	if (IsValid(BusinessStorageDataAsset))
	{
		ItemWrapper->SetItemIconTextureDirectoryPath(BusinessStorageDataAsset->ItemIconTextureDirectoryPath);
	}

	return ItemWrapper;
}

/**
 * @brief ItemSubsystem에 임시 저장된 아이템들을 경영 인벤토리 저장소로 옮긴다.
 *
 * - GameInstance에서 UInv_ItemSubsystem을 가져온다.
 * - ItemSubsystem의 모든 아이템 엔트리를 순회한다.
 * - ExternalItemId를 경영 인벤토리 RowName으로 사용한다.
 * - ItemCount만큼 저장소에 아이템을 추가한다.
 * - 이동이 끝나면 ItemSubsystem을 비운다.
 */
void UBusinessStorageController::ImportItemsFromItemSubsystem()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return;
	}

	UInv_ItemSubsystem* ItemSubsystem = GameInstance->GetSubsystem<UInv_ItemSubsystem>();
	if (!IsValid(ItemSubsystem))
	{
		return;
	}

	const TArray<FInv_ItemSubsystemEntry> ItemEntries = ItemSubsystem->GetAllItems();

	for (const FInv_ItemSubsystemEntry& Entry : ItemEntries)
	{
		if (Entry.ExternalItemId.IsNone() || Entry.ItemCount <= 0)
		{
			continue;
		}

		AddItem(Entry.ExternalItemId, Entry.ItemCount);
	}

	ItemSubsystem->ClearItems();
}

// 모든아이템 추가치트
void UBusinessStorageController::AddAllItemTest(int32 Count)
{
	for (const auto& item : ItemTypeCacheMap)
	{
		if (item.Value == EBusinessItemType::BusinessItemType_Ingredient)
			AddItem(item.Key, Count);
	}
}
