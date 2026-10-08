#include "MetropiaKettleWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ListViewBase.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "MetropiaKettleDetailWidget.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessIngredientWrapper.h"
#include "Metropia/UI/Business/Recipe/Inventory/BusinessInventory.h"
#include "Metropia/UI/Business/Storage/BusinessStorageController.h"

UBusinessInventory* UMetropiaKettleWidget::FindBusinessInventoryFromWrapper(const UBusinessItemWrapperBase* ItemWrapper)
{
	if (!IsValid(ItemWrapper))
	{
		return nullptr;
	}

	UListViewBase* OwningListView = ItemWrapper->GetOwningListView();
	return IsValid(OwningListView) ? OwningListView->GetTypedOuter<UBusinessInventory>() : nullptr;
}

void UMetropiaKettleWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RegisterStorageController();
	BuildFoodRecipeCache();
	UpdateCurrentFoodResult();
	UpdateCookButtonEnabled();

	// 리셋버튼 바인딩
	if (IsValid(ResetButton))
	{
		ResetButton->OnClicked.AddUniqueDynamic(this, &ThisClass::ClearDroppedIngredients);
	}

	// 케틀에 드롭된 재료가 변할 때 세부 정보 위젯이 지상/지하 비율을 갱신하도록 연결합니다.
	if (IsValid(WBP_KettleDetail))
	{
		OnKettleUpdated.AddUniqueDynamic(WBP_KettleDetail, &UMetropiaKettleDetailWidget::UpdateOriginDetail);
		WBP_KettleDetail->UpdateOriginDetail(DroppedIngredients);
	}
	
	// TODO::Cook버튼 바인딩
}

bool UMetropiaKettleWidget::TryDropIngredient(UBusinessIngredientWrapper* IngredientWrapper, const FVector2D& ScreenPosition, UUserWidget* DroppedWidget)
{
	if (!IsValid(KettleImage) || !IsValid(KettleCanvas) || !IsValid(IngredientWrapper) || !IsValid(DroppedWidget))
	{
		return false;
	}

	const FGeometry KettleGeometry = KettleImage->GetCachedGeometry();
	const FVector2D KettleLocalPosition = KettleGeometry.AbsoluteToLocal(ScreenPosition);
	const FVector2D KettleLocalSize = KettleGeometry.GetLocalSize();
	const bool bIsInsideKettle =
		KettleLocalPosition.X >= 0.0f &&
		KettleLocalPosition.Y >= 0.0f &&
		KettleLocalPosition.X <= KettleLocalSize.X &&
		KettleLocalPosition.Y <= KettleLocalSize.Y;

	if (!bIsInsideKettle)
	{
		return false;
	}

	const FGeometry CanvasGeometry = KettleCanvas->GetCachedGeometry();
	const FVector2D CanvasLocalPosition = CanvasGeometry.AbsoluteToLocal(ScreenPosition);

	DroppedWidget->RemoveFromParent();
	DroppedWidget->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = KettleCanvas->AddChildToCanvas(DroppedWidget);
	if (!IsValid(CanvasSlot))
	{
		return false;
	}

	CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CanvasSlot->SetAutoSize(false);
	CanvasSlot->SetSize(DroppedIngredientSize);
	CanvasSlot->SetPosition(CanvasLocalPosition);
	CanvasSlot->SetZOrder(DroppedIngredients.Num() + 1);

	// 재료 데이터 추가
	FKettleIngredientEntry DroppedIngredient;
	DroppedIngredient.IngredientWrapper = IngredientWrapper;
	DroppedIngredient.DropLocalPosition = CanvasLocalPosition;
	DroppedIngredient.DroppedWidget = DroppedWidget;
	DroppedIngredients.Add(DroppedIngredient);
	AddDroppedIngredientCount(IngredientWrapper->GetItemRowName());
	UpdateCurrentFoodResult();
	UpdateCookButtonEnabled();
	OnCurrentFoodUpdated.Broadcast();

	// 케틀 변경이벤트 브로드캐스팅
	OnKettleUpdated.Broadcast(DroppedIngredients);
	
	return true;
}

void UMetropiaKettleWidget::ClearDroppedIngredients()
{
	for (const FKettleIngredientEntry& DroppedIngredient : DroppedIngredients)
	{
		if (IsValid(DroppedIngredient.IngredientWrapper))
		{
			if (UBusinessInventory* BusinessInventory = FindBusinessInventoryFromWrapper(DroppedIngredient.IngredientWrapper))
			{
				BusinessInventory->RestoreItem(DroppedIngredient.IngredientWrapper);
			}
		}
		
		if (IsValid(DroppedIngredient.DroppedWidget))
		{
			DroppedIngredient.DroppedWidget->RemoveFromParent();
		}
	}

	DroppedIngredients.Reset();
	ResetDroppedIngredientCounts();
	ClearCurrentFoodResult();
	UpdateCookButtonEnabled();
	OnCurrentFoodUpdated.Broadcast();
	OnKettleUpdated.Broadcast(DroppedIngredients);
}

bool UMetropiaKettleWidget::IsCurrentFoodFailFood() const
{
	return !CurrentFoodRowName.IsNone() && CurrentFoodRowName == FailFoodRowName;
}

void UMetropiaKettleWidget::RegisterStorageController()
{
	if (StorageController.IsValid())
	{
		return;
	}

	if (APlayerController* OwningPlayer = GetOwningPlayer())
	{
		StorageController = OwningPlayer->FindComponentByClass<UBusinessStorageController>();
	}
}

void UMetropiaKettleWidget::BuildFoodRecipeCache()
{
	if (bFoodRecipeCacheBuilt)
	{
		return;
	}

	RegisterStorageController();
	UBusinessStorageController* StorageControllerPtr = StorageController.Get();
	if (!IsValid(StorageControllerPtr))
	{
		return;
	}

	FoodRecipeCacheMap.Reset();
	FoodRecipeCacheRowNames.Reset();

	TArray<FName> FoodRowNames;
	StorageControllerPtr->GetItemTableRowNamesByType(BusinessItemType_Food, FoodRowNames);
	for (const FName FoodRowName : FoodRowNames)
	{
		FBusinessFoodData FoodData;
		if (!StorageControllerPtr->GetRowDataByType<FBusinessFoodData>(BusinessItemType_Food, FoodRowName, FoodData))
		{
			continue;
		}

		FBusinessFoodRecipeCache RecipeCache;
		RecipeCache.FoodData = FoodData;
		RecipeCache.RequiredIngredientCountMap = BuildRequiredIngredientCountMap(FoodData.Recipe, RecipeCache.RequiredIngredientTotalCount);
		if (RecipeCache.RequiredIngredientTotalCount <= 0)
		{
			continue;
		}

		FoodRecipeCacheMap.Add(FoodRowName, RecipeCache);
		FoodRecipeCacheRowNames.Add(FoodRowName);
	}

	bFoodRecipeCacheBuilt = true;
}

void UMetropiaKettleWidget::ThrowAwayKettle()
{
	for (const FKettleIngredientEntry& DroppedIngredient : DroppedIngredients)
	{
		if (IsValid(DroppedIngredient.DroppedWidget))
		{
			DroppedIngredient.DroppedWidget->RemoveFromParent();
		}
	}
	
	DroppedIngredients.Reset();
	ResetDroppedIngredientCounts();
	ClearCurrentFoodResult();
	UpdateCookButtonEnabled();
	OnCurrentFoodUpdated.Broadcast();
	OnKettleUpdated.Broadcast(DroppedIngredients);
}

void UMetropiaKettleWidget::UpdateCurrentFoodResult()
{
	BuildFoodRecipeCache();

	FName BestFoodRowName = NAME_None;
	const FBusinessFoodRecipeCache* BestRecipeCache = nullptr;
	for (const FName FoodRowName : FoodRecipeCacheRowNames)
	{
		const FBusinessFoodRecipeCache* RecipeCache = FoodRecipeCacheMap.Find(FoodRowName);
		if (!RecipeCache || !IsRecipeSatisfied(*RecipeCache))
		{
			continue;
		}

		// 재료가 더 들어가도 되는 규칙에서는 더 구체적인 레시피를 우선합니다.
		if (!BestRecipeCache || RecipeCache->RequiredIngredientTotalCount > BestRecipeCache->RequiredIngredientTotalCount)
		{
			BestFoodRowName = FoodRowName;
			BestRecipeCache = RecipeCache;
		}
	}

	if (BestRecipeCache)
	{
		CurrentFoodRowName = BestFoodRowName;
		CurrentFoodData = BestRecipeCache->FoodData;
		bHasCurrentFood = true;
		return;
	}

	if (DroppedIngredients.Num() >= 2 && TrySetCurrentFoodResultByRowName(FailFoodRowName))
	{
		return;
	}

	ClearCurrentFoodResult();
}

void UMetropiaKettleWidget::ClearCurrentFoodResult()
{
	CurrentFoodRowName = NAME_None;
	CurrentFoodData = FBusinessFoodData();
	bHasCurrentFood = false;
}

bool UMetropiaKettleWidget::TrySetCurrentFoodResultByRowName(const FName FoodRowName)
{
	if (FoodRowName.IsNone())
	{
		return false;
	}

	RegisterStorageController();
	UBusinessStorageController* StorageControllerPtr = StorageController.Get();
	if (!IsValid(StorageControllerPtr))
	{
		return false;
	}

	FBusinessFoodData FoodData;
	if (!StorageControllerPtr->GetRowDataByType<FBusinessFoodData>(BusinessItemType_Food, FoodRowName, FoodData))
	{
		return false;
	}

	CurrentFoodRowName = FoodRowName;
	CurrentFoodData = FoodData;
	bHasCurrentFood = true;
	return true;
}

void UMetropiaKettleWidget::AddDroppedIngredientCount(FName IngredientRowName)
{
	if (IngredientRowName.IsNone())
	{
		return;
	}

	int32& DroppedCount = DroppedIngredientCountMap.FindOrAdd(IngredientRowName);
	++DroppedCount;
}

void UMetropiaKettleWidget::ResetDroppedIngredientCounts()
{
	DroppedIngredientCountMap.Reset();
}

void UMetropiaKettleWidget::UpdateCookButtonEnabled()
{
	if (IsValid(CookButton))
	{
		CookButton->SetIsEnabled(DroppedIngredients.Num() >= 2);
	}
}

TMap<FName, int32> UMetropiaKettleWidget::BuildRequiredIngredientCountMap(const TArray<FName>& Recipe, int32& OutRequiredIngredientTotalCount) const
{
	TMap<FName, int32> RequiredIngredientCountMap;
	OutRequiredIngredientTotalCount = 0;

	for (const FName IngredientRowName : Recipe)
	{
		if (IngredientRowName.IsNone())
		{
			continue;
		}

		int32& RequiredCount = RequiredIngredientCountMap.FindOrAdd(IngredientRowName);
		++RequiredCount;
		++OutRequiredIngredientTotalCount;
	}

	return RequiredIngredientCountMap;
}

bool UMetropiaKettleWidget::IsRecipeSatisfied(const FBusinessFoodRecipeCache& FoodRecipeCache) const
{
	for (const TPair<FName, int32>& RequiredIngredientPair : FoodRecipeCache.RequiredIngredientCountMap)
	{
		const int32 DroppedCount = DroppedIngredientCountMap.FindRef(RequiredIngredientPair.Key);
		if (DroppedCount < RequiredIngredientPair.Value)
		{
			return false;
		}
	}

	return true;
}

UTexture2D* UMetropiaKettleWidget::GetCurrentFoodIconTexture() const
{
	if (!bHasCurrentFood)
	{
		return nullptr;
	}

	return LoadFoodIconTexture(CurrentFoodData.ImageName);
}

void UMetropiaKettleWidget::AddFood(bool IsSucceed)
{
	const FName FoodRowName = IsSucceed && !CurrentFoodRowName.IsNone()
		? CurrentFoodRowName
		: FailFoodRowName;

	if (UBusinessStorageController* StorageControllerPtr = StorageController.Get();
		StorageControllerPtr && !FoodRowName.IsNone())
	{
		StorageControllerPtr->AddItem(FoodRowName);
	}

	ThrowAwayKettle();
}

UTexture2D* UMetropiaKettleWidget::LoadFoodIconTexture(const FString& ImageName) const
{
	const FString TextureObjectPath = BuildFoodIconTextureObjectPath(ImageName);
	if (TextureObjectPath.IsEmpty())
	{
		return nullptr;
	}

	return LoadObject<UTexture2D>(nullptr, *TextureObjectPath);
}

FString UMetropiaKettleWidget::BuildFoodIconTextureObjectPath(const FString& ImageName) const
{
	FString CleanImageName = ImageName.TrimStartAndEnd();
	if (CleanImageName.IsEmpty())
	{
		return FString();
	}

	CleanImageName.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanImageName.RemoveFromStart(TEXT("/"));

	FString CleanDirectoryPath = FoodIconTextureDirectoryPath.TrimStartAndEnd();
	if (CleanDirectoryPath.IsEmpty())
	{
		return FString();
	}

	CleanDirectoryPath.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanDirectoryPath.RemoveFromEnd(TEXT("/"));

	const FString Extension = FPaths::GetExtension(CleanImageName);
	if (!Extension.IsEmpty())
	{
		CleanImageName.LeftChopInline(Extension.Len() + 1);
	}

	const FString AssetName = FPaths::GetBaseFilename(CleanImageName);
	if (AssetName.IsEmpty())
	{
		return FString();
	}

	return FString::Printf(TEXT("%s/%s.%s"), *CleanDirectoryPath, *CleanImageName, *AssetName);
}
