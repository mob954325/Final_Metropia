#include "BusinessInventory.h"

#include "../Kettle/MetropiaKettleWidget.h"
#include "BusinessItemSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "CommonTileView.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/UI/Business/Data/BusinessStorageDataAsset.h"
#include "Metropia/UI/Business/Item/BusinessItemDetailWidget.h"
#include "Metropia/UI/Business/Storage/BusinessStorageController.h"
#include "Metropia/UI/Business/Storage/BusinessStorageFunctionLibrary.h"

void UBusinessInventory::NativeConstruct()
{
	Super::NativeConstruct();
	
	RegisterStoreComponent();
	BindStoreComponent();
	
	RefreshIngredientItemsFromStoreComponent();
}

void UBusinessInventory::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(ActiveItemDetailWidget))
	{
		UpdateItemDetailWidgetPosition();
	}
}

void UBusinessInventory::NativeDestruct()
{
	RemoveItemDetailWidget();
	ClearDeferredInventoryRefreshTimer();
	UnbindStoreComponent();

	Super::NativeDestruct();
}

// 뷰 비우기
void UBusinessInventory::ClearViewItems()
{
	RemoveItemDetailWidget();

	if (IsValid(CommonTileView))
	{
		CommonTileView->ClearListItems();
	}

	ItemWrappers.Reset();
}

// 인벤토리 리프레쉬
// 요리재료와 완성된 음식을 받아온다.
void UBusinessInventory::RefreshIngredientItemsFromStoreComponent()
{
	ClearViewItems();

	if (!IsValid(CommonTileView))
	{
		return;
	}
	
	if (!StoreComponent.IsValid())
	{
		return;
	}

	TArray<FBusinessItem> StoredIngredientItems;
	StoreComponent->GetStoredItemsByType(BusinessItemType_Ingredient, StoredIngredientItems);

	for (const FBusinessItem& StoredIngredientItem : StoredIngredientItems)
	{
		FBusinessIngredientData IngredientData;
		if (StoreComponent->GetRowData<FBusinessIngredientData>(StoredIngredientItem.RowName, IngredientData))
		{
			CreateOrUpdateIngredientViewItem(StoredIngredientItem, IngredientData);
		}
	}
	
	TArray<FBusinessItem> StoredFoodItems;
	StoreComponent->GetStoredItemsByType(BusinessItemType_Food, StoredFoodItems);

	for (const FBusinessItem& StoredFoodItem : StoredFoodItems)
	{
		FBusinessFoodData FoodData;
		if (StoreComponent->GetRowData<FBusinessFoodData>(StoredFoodItem.RowName, FoodData))
		{
			CreateOrUpdateFoodViewItem(StoredFoodItem, FoodData);
		}
	}
}

void UBusinessInventory::CreateOrUpdateIngredientViewItem(const FBusinessItem& BusinessItem, const FBusinessIngredientData& IngredientData)
{
	if (!IsValid(CommonTileView))
	{
		return;
	}

	if (BusinessItem.RowName.IsNone())
	{
		return;
	}

	if (BusinessItem.ItemCount <= 0)
	{
		return;
	}

	UBusinessIngredientWrapper* ItemObject = NewObject<UBusinessIngredientWrapper>(this);
	if (!IsValid(ItemObject))
	{
		return;
	}

	ItemObject->RowData = IngredientData;
	ApplyStorageDataAsset(ItemObject);
	ItemObject->SetItemRowName(BusinessItem.RowName);
	ItemObject->SetItemCount(BusinessItem.ItemCount);
	ItemObject->SetOwningListView(CommonTileView);
	ItemObject->SetTargetKettle(KettleWidget.Get());

	ItemWrappers.Add(ItemObject);
	CommonTileView->AddItem(ItemObject);
}

void UBusinessInventory::CreateOrUpdateFoodViewItem(const FBusinessItem& BusinessItem, const FBusinessFoodData& FoodData)
{
	if (!IsValid(CommonTileView))
	{
		return;
	}

	if (BusinessItem.RowName.IsNone())
	{
		return;
	}

	if (BusinessItem.ItemCount <= 0)
	{
		return;
	}

	UBusinessFoodWrapper* ItemObject = NewObject<UBusinessFoodWrapper>(this);
	if (!IsValid(ItemObject))
	{
		return;
	}

	ItemObject->RowData = FoodData;
	ApplyStorageDataAsset(ItemObject);
	ItemObject->SetItemRowName(BusinessItem.RowName);
	ItemObject->SetItemCount(BusinessItem.ItemCount);
	ItemObject->SetOwningListView(CommonTileView);

	ItemWrappers.Add(ItemObject);
	CommonTileView->AddItem(ItemObject);
}

void UBusinessInventory::SetKettleWidget(UMetropiaKettleWidget* InKettleWidget)
{
	KettleWidget = InKettleWidget;

	for (const TObjectPtr<UBusinessItemWrapperBase>& ItemWrapper : ItemWrappers)
	{
		UBusinessIngredientWrapper* IngredientWrapper = Cast<UBusinessIngredientWrapper>(ItemWrapper);
		if (IsValid(IngredientWrapper))
		{
			IngredientWrapper->SetTargetKettle(InKettleWidget);
		}
	}
}

bool UBusinessInventory::RemoveItem(UBusinessItemWrapperBase* ItemObject)
{
	if (!IsValid(ItemObject))
	{
		return false;
	}

	if (ItemObject->GetItemRowName().IsNone() || ItemObject->GetItemCount() <= 0)
	{
		return false;
	}

	if (!StoreComponent.IsValid())
	{
		RegisterStoreComponent();
	}

	if (!StoreComponent.IsValid())
	{
		return false;
	}

	if (!StoreComponent->RemoveItem(ItemObject->GetItemRowName(), 1))
	{
		return false;
	}

	FBusinessItem StoredItem;
	if (StoreComponent->FindStoredItem(ItemObject->GetItemRowName(), StoredItem))
	{
		ApplyItemCountChange(ItemObject, StoredItem.ItemCount, true);
	}
	else
	{
		ApplyItemCountChange(ItemObject, 0, true);
	}

	return true;
}

bool UBusinessInventory::RestoreItem(UBusinessItemWrapperBase* ItemObject)
{
	if (!IsValid(ItemObject))
	{
		return false;
	}

	if (ItemObject->GetItemRowName().IsNone())
	{
		return false;
	}

	if (!StoreComponent.IsValid())
	{
		RegisterStoreComponent();
	}

	if (!StoreComponent.IsValid())
	{
		return false;
	}

	if (!StoreComponent->AddItem(ItemObject->GetItemRowName(), 1))
	{
		return false;
	}

	FBusinessItem StoredItem;
	if (StoreComponent->FindStoredItem(ItemObject->GetItemRowName(), StoredItem))
	{
		ApplyItemCountChange(ItemObject, StoredItem.ItemCount, true);
	}
	else
	{
		ApplyItemCountChange(ItemObject, ItemObject->GetItemCount() + 1, true);
	}

	return true;
}

void UBusinessInventory::HandleItemSlotHovered(const FName RowName)
{
	if (RowName.IsNone())
	{
		return;
	}

	if (!StoreComponent.IsValid())
	{
		RegisterStoreComponent();
	}

	if (!StoreComponent.IsValid())
	{
		return;
	}

	UBusinessItemWrapperBase* HoveredItemWrapper = FindItemWrapper(RowName);
	if (!IsValid(HoveredItemWrapper))
	{
		return;
	}

	UBusinessItemDetailWidget* DetailWidget = GetOrCreateItemDetailWidget();
	if (!IsValid(DetailWidget))
	{
		return;
	}

	HoveredItemRowName = RowName;
	DetailWidget->SetItemWrapper(HoveredItemWrapper);
	DetailWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	UpdateItemDetailWidgetPosition();
}

void UBusinessInventory::HandleItemSlotUnhovered(const FName RowName)
{
	if (!HoveredItemRowName.IsNone() && !RowName.IsNone() && HoveredItemRowName != RowName)
	{
		return;
	}

	RemoveItemDetailWidget();
}

void UBusinessInventory::RefreshInventoryView() const
{
	if (IsValid(CommonTileView))
	{
		CommonTileView->RequestRefresh();
	}
}

void UBusinessInventory::HandleBusinessItemChanged(FBusinessItem BusinessItem)
{
	if (BusinessItem.ItemType == BusinessItemType_Ingredient || BusinessItem.ItemType == BusinessItemType_Food)
	{
		UBusinessItemWrapperBase* ExistingItemWrapper = FindItemWrapper(BusinessItem.RowName);
		if (IsValid(ExistingItemWrapper))
		{
			ApplyItemCountChange(ExistingItemWrapper, BusinessItem.ItemCount, true);
			if (BusinessItem.ItemCount <= 0)
			{
				RequestDeferredInventoryRefresh();
			}
			else
			{
				if (!HasDepletedItemWrapper())
				{
					ClearDeferredInventoryRefreshTimer();
				}
			}
			return;
		}

		if (BusinessItem.ItemCount > 0)
		{
			RefreshIngredientItemsFromStoreComponent();
		}
	}
}

UBusinessItemDetailWidget* UBusinessInventory::GetOrCreateItemDetailWidget()
{
	if (IsValid(ActiveItemDetailWidget))
	{
		return ActiveItemDetailWidget;
	}

	if (!ItemDetailWidget)
	{
		UKismetSystemLibrary::PrintString(GetWorld(), TEXT("UBusinessInventory::ItemDetailWidget Class is not valid !!"));
		return nullptr;
	}

	ActiveItemDetailWidget = CreateWidget<UBusinessItemDetailWidget>(GetOwningPlayer(), ItemDetailWidget);
	if (IsValid(ActiveItemDetailWidget))
	{
		ActiveItemDetailWidget->AddToViewport(1001);
	}

	return ActiveItemDetailWidget;
}

UBusinessItemWrapperBase* UBusinessInventory::FindItemWrapper(const FName RowName) const
{
	for (const TObjectPtr<UBusinessItemWrapperBase>& ItemWrapper : ItemWrappers)
	{
		if (IsValid(ItemWrapper) && ItemWrapper->GetItemRowName() == RowName)
		{
			return ItemWrapper.Get();
		}
	}

	return nullptr;
}

UBusinessItemSlot* UBusinessInventory::FindItemSlotWidget(UBusinessItemWrapperBase* ItemObject) const
{
	if (!IsValid(CommonTileView) || !IsValid(ItemObject))
	{
		return nullptr;
	}

	return CommonTileView->GetEntryWidgetFromItem<UBusinessItemSlot>(ItemObject);
}

bool UBusinessInventory::HasDepletedItemWrapper() const
{
	for (const TObjectPtr<UBusinessItemWrapperBase>& ItemWrapper : ItemWrappers)
	{
		if (IsValid(ItemWrapper) && ItemWrapper->IsDepleted())
		{
			return true;
		}
	}

	return false;
}

void UBusinessInventory::ApplyItemCountChange(UBusinessItemWrapperBase* ItemObject, const int32 NewCount, const bool bPlayAnimation)
{
	if (!IsValid(ItemObject))
	{
		return;
	}

	const int32 PreviousCount = ItemObject->GetItemCount();
	ItemObject->SetItemCount(NewCount);

	UBusinessItemSlot* ItemSlotWidget = FindItemSlotWidget(ItemObject);
	if (!IsValid(ItemSlotWidget))
	{
		return;
	}

	ItemSlotWidget->SetItemVisual(ItemObject->GetItemIconTexture(), ItemObject->GetItemCount());
	if (bPlayAnimation)
	{
		ItemSlotWidget->PlayItemCountChangedAnimation(PreviousCount, ItemObject->GetItemCount());
	}
}

void UBusinessInventory::RemoveItemDetailWidget()
{
	if (IsValid(ActiveItemDetailWidget))
	{
		ActiveItemDetailWidget->RemoveFromParent();
	}

	ActiveItemDetailWidget = nullptr;
	HoveredItemRowName = NAME_None;
}

// 아이템 툴팁(디테일) 위치업데이트 함수
void UBusinessInventory::UpdateItemDetailWidgetPosition() const
{
	if (!IsValid(ActiveItemDetailWidget))
	{
		return;
	}

	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	ActiveItemDetailWidget->SetPositionInViewport(MousePosition + ItemDetailWidgetMouseOffset, false);
}

// StoreComponent 유효성체크 & 없으면 받아오기
void UBusinessInventory::RegisterStoreComponent()
{
	if (StoreComponent.IsValid())
	{
		return;
	}

	bool bHasStorageController = false;
	if (UBusinessStorageController* StorageController = UBusinessStorageFunctionLibrary::GetStorageController(this, bHasStorageController))
	{
		StoreComponent = StorageController;
		return;
	}
	
	// 실패했을때
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("UBusinessInventory::RegisterStoreComponent : StoreComponent is not valid !!"));
}

void UBusinessInventory::ApplyStorageDataAsset(UBusinessItemWrapperBase* ItemObject)
{
	if (!IsValid(ItemObject))
	{
		return;
	}

	bool bHasStorageController = false;
	const UBusinessStorageController* StorageController = UBusinessStorageFunctionLibrary::GetStorageController(this, bHasStorageController);
	if (!bHasStorageController || !IsValid(StorageController) || !IsValid(StorageController->BusinessStorageDataAsset))
	{
		return;
	}

	ItemObject->SetItemIconTextureDirectoryPath(StorageController->BusinessStorageDataAsset->ItemIconTextureDirectoryPath);
}

// 아이템 변경 이벤트 바인딩
void UBusinessInventory::BindStoreComponent()
{
	if (!StoreComponent.IsValid())
	{
		return;
	}

	StoreComponent->OnBusinessItemChanged.AddUniqueDynamic(this, &UBusinessInventory::HandleBusinessItemChanged);
}

// 아이템 변경 이벤트 언바인딩
void UBusinessInventory::UnbindStoreComponent()
{
	if (StoreComponent.IsValid())
	{
		StoreComponent->OnBusinessItemChanged.RemoveDynamic(this, &UBusinessInventory::HandleBusinessItemChanged);
	}

	StoreComponent.Reset();
}

void UBusinessInventory::RequestDeferredInventoryRefresh()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		DeferredInventoryRefreshTimerHandle,
		this,
		&ThisClass::RefreshIngredientItemsFromStoreComponent,
		0.25f,
		false);
}

void UBusinessInventory::ClearDeferredInventoryRefreshTimer()
{
	UWorld* World = GetWorld();
	if (IsValid(World) && DeferredInventoryRefreshTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(DeferredInventoryRefreshTimerHandle);
	}
}
