#include "BusinessFoodContainerWidget.h"
#include "Metropia/UI/Business/Storage/BusinessStorageController.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "CommonListView.h"
#include "FoodContainer/BusinessFoodDragDropOperation.h"
#include "FoodContainer/BusinessFoodListViewBase.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"
#include "Metropia/UI/Business/Storage/BusinessStorageFunctionLibrary.h"

// 창고컨트롤러로부터 음식만 가져오기
void UBusinessFoodContainerWidget::UpdateFoodContainer(UBusinessStorageController* StorageController)
{
	bool bHasStorageController = false;
	UBusinessStorageController* TargetStorageController = StorageController;
	if (!IsValid(TargetStorageController))
	{
		TargetStorageController = UBusinessStorageFunctionLibrary::GetStorageController(this, bHasStorageController);
	}
	
	if (IsValid(TargetStorageController))
	{
		// 목록 초기화
		FoodContainerListView->FoodListView->ClearListItems();
		
		// 아이템 가져오기
		TArray<FBusinessItem> foods;
		TargetStorageController->GetStoredItemsByType(EBusinessItemType::BusinessItemType_Food, foods);
		
		if (!foods.IsEmpty())
		{
			for (auto& food : foods)
			{
				FBusinessFoodData foodData;
				if (TargetStorageController->GetRowData<FBusinessFoodData>(food.RowName, foodData))
				{
					UBusinessFoodWrapper* foodWrapper = NewObject<UBusinessFoodWrapper>(this);
					foodWrapper->RowData = foodData;
					foodWrapper->SetItemRowName(food.RowName);
					foodWrapper->SetItemCount(food.ItemCount);
					if (IsValid(TargetStorageController->BusinessStorageDataAsset))
					{
						foodWrapper->SetItemIconTextureDirectoryPath(TargetStorageController->BusinessStorageDataAsset->ItemIconTextureDirectoryPath);
					}
					
					AddItem(foodWrapper);	
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("UBusinessFoodContainerWidget::UpdateFoodContainer : Food %s rowdata not exist!! check StorageController.."), *food.RowName.ToString());
				}
			}
		}
	}
}

bool UBusinessFoodContainerWidget::HandleFoodItemDragDetected(UObject* Item, UDragDropOperation* InOperation)
{
	if (UBusinessFoodDragDropOperation* operation = Cast<UBusinessFoodDragDropOperation>(InOperation))
	{
		// operation->DraggedItemObject = Item;
		// operation->SourceListView = FoodContainerListView->FoodListView;
		// operation->SourceIndex = FoodContainerListView ? FoodContainerListView->FoodListView->GetIndexForItem(Item) : INDEX_NONE;
		operation->DragCount = 1;
		
		// 성공
		return true;
	}
	
	// 실패
	return false;
}

void UBusinessFoodContainerWidget::AddItem(UBusinessFoodWrapper* FoodWrapper) const
{
	if (FoodWrapper && FoodContainerListView)
	{
		FoodWrapper->SetOwningListView(FoodContainerListView->FoodListView);
		FoodContainerListView->AddItem(FoodWrapper);
	}
}
