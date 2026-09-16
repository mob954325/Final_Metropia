#include "Metropia/UI/Battle/Upgrade/MetropiaUpgradeSpatial.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "CommonListView.h"
#include "MetropiaUpgradeItemDetailWidget.h"
#include "MetropiaUpgradeTreeWidget.h"
#include "UpgradeUpperTierItemObjectData.h"
#include "UpgradeUpperTierItemSlotWidget.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Upgrade/Inv_ItemUpgradeTypes.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Widgets/Composite/Inv_CompositeBase.h"
#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Widgets/Composite/Inv_Leaf_LabeledValue.h"
#include "Widgets/Composite/Inv_Leaf_Text.h"
#include "Widgets/ItemDescription/Inv_ItemDescription.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Misc/Paths.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"

UMetropiaUpgradeSpatial::UMetropiaUpgradeSpatial(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UInv_ItemDescription> ItemDescriptionClassFinder(
		TEXT("/Inventory/Widgets/Inventory/ItemDescription/WBP_InventoryItemDescription")
	);

	if (ItemDescriptionClassFinder.Succeeded())
	{
		ItemDescriptionClass = ItemDescriptionClassFinder.Class;
	}
}

void UMetropiaUpgradeSpatial::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(CommonListView_UpwardItemsListView))
	{
		CommonListView_UpwardItemsListView->OnItemClicked().AddUObject(
			this,
			&UMetropiaUpgradeSpatial::HandleUpwardItemClicked
		);
	}

	if (IsValid(WBP_MetropiaUpgradeTreeWidget))
	{
		WBP_MetropiaUpgradeTreeWidget->SetUpgradeRecipeData(UpgradeRecipeDataTable);
		WBP_MetropiaUpgradeTreeWidget->SetItemCatalogData(ItemCatalogDataTable);
		WBP_MetropiaUpgradeTreeWidget->OnTreeNodeClicked.AddUniqueDynamic(
			this,
			&UMetropiaUpgradeSpatial::HandleTreeNodeClicked
		);
		WBP_MetropiaUpgradeTreeWidget->OnTreeNodeHovered.AddUniqueDynamic(
			this,
			&ThisClass::ShowHoveredItemDescription
		);
		WBP_MetropiaUpgradeTreeWidget->OnTreeNodeUnhovered.AddUniqueDynamic(
			this,
			&ThisClass::HideHoveredItemDescription
		);
	}

	if (IsValid(WBP_MetropiaUpgradeItemDetailWidget))
	{
		WBP_MetropiaUpgradeItemDetailWidget->OnUpgradeButtonClicked.AddUniqueDynamic(
			this,
			&ThisClass::HandleUpgradeButtonClicked
		);
		WBP_MetropiaUpgradeItemDetailWidget->OnItemIconHovered.AddUniqueDynamic(
			this,
			&ThisClass::ShowHoveredItemDescription
		);
		WBP_MetropiaUpgradeItemDetailWidget->OnItemIconUnhovered.AddUniqueDynamic(
			this,
			&ThisClass::HideHoveredItemDescription
		);
	}

	if (UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this))
	{
		InventoryComponent->SetUpgradeRecipeTable(UpgradeRecipeDataTable);
	}
}

void UMetropiaUpgradeSpatial::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(HoveredItemDescription) && HoveredItemDescription->GetVisibility() != ESlateVisibility::Collapsed)
	{
		SetHoveredItemDescriptionSizeAndPosition(HoveredItemDescription);
	}
}

void UMetropiaUpgradeSpatial::NativeDestruct()
{
	if (IsValid(HoveredItemDescription))
	{
		HoveredItemDescription->RemoveFromParent();
		HoveredItemDescription = nullptr;
	}

	Super::NativeDestruct();
}

void UMetropiaUpgradeSpatial::ShowHoveredItemDescription(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return;
	}

	UInv_ItemDescription* DescriptionWidget = GetHoveredItemDescription();
	if (!IsValid(DescriptionWidget))
	{
		return;
	}

	HoveredDescriptionItemId = ItemId;
	DescriptionWidget->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (!TryApplyDescriptionFromCatalog(ItemId, DescriptionWidget) &&
		!TryAssimilateDescriptionFromManifest(ItemId, DescriptionWidget))
	{
		ApplyCatalogDescriptionText(
			DescriptionWidget,
			FText::FromName(ItemId),
			FText::FromString(TEXT("타입")),
			FText::FromString(TEXT("Effect")),
			0,
			FText::FromString(TEXT("아이템 내용")),
			GetItemIcon(ItemId)
		);
	}

	SetHoveredItemDescriptionSizeAndPosition(DescriptionWidget);
}

void UMetropiaUpgradeSpatial::HideHoveredItemDescription(FName ItemId)
{
	if (!ItemId.IsNone() && HoveredDescriptionItemId != ItemId)
	{
		return;
	}

	HoveredDescriptionItemId = NAME_None;

	if (IsValid(HoveredItemDescription))
	{
		HoveredItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMetropiaUpgradeSpatial::RefreshByItemId(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return;
	}

	CurrentInventoryItem = nullptr;
	CurrentViewedItemId = ItemId;

	RefreshUpwardItemList(ItemId);
	RefreshDetailByItemId(ItemId);

	if (IsValid(WBP_MetropiaUpgradeTreeWidget))
	{
		WBP_MetropiaUpgradeTreeWidget->SetUpgradeRecipeData(UpgradeRecipeDataTable);
		WBP_MetropiaUpgradeTreeWidget->SetItemCatalogData(ItemCatalogDataTable);
		WBP_MetropiaUpgradeTreeWidget->ShowSingleItem(ItemId);
	}
}

/**
 * @brief	인벤토리에서 아이템을 클릭 했을 때 오른쪽 업그레이드 위젯을 업데이트 하는 함수
 * @details 
 *			여기가 업그레이드 위젯의 시작점
 *			인벤토리 플러그인의 UInv_InventoryGrid에 델리게이트로 함수를 연결합니다
 * @param InventoryItem 
 * 
 * @note	TAG : 아이템 업그레이드 위젯
 */
void UMetropiaUpgradeSpatial::RefreshByInventoryItem(UInv_InventoryItem* InventoryItem)
{
	if (!IsValid(InventoryItem))
	{
		return;
	}

	const FName ItemId = GetItemIdFromInventoryItem(InventoryItem);
	CurrentInventoryItem = InventoryItem;
	CurrentViewedItemId = ItemId;

	if (IsValid(WBP_MetropiaUpgradeItemDetailWidget))
	{
		if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
		{
			WBP_MetropiaUpgradeItemDetailWidget->SetItemDetailFromCatalogRow(*CatalogRow);
		}
		else
		{
			// ItemId가 없어도 Manifest 기반 디테일 정보는 표시할 수 있다.
			WBP_MetropiaUpgradeItemDetailWidget->SetInventoryItemDetail(InventoryItem);
		}
	}

	// ItemId가 없으면 레시피 검색과 제작 트리는 아직 표시할 수 없다.
	if (ItemId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaUpgradeSpatial::RefreshByInventoryItem : ItemId is None. Check Identity Fragment."));
		CurrentSelectedUpperTierItem = nullptr;
		CurrentSelectedRecipeRowName = NAME_None;

		if (IsValid(CommonListView_UpwardItemsListView))
		{
			CommonListView_UpwardItemsListView->ClearListItems();
		}

		if (IsValid(WBP_MetropiaUpgradeTreeWidget))
		{
			WBP_MetropiaUpgradeTreeWidget->SetUpgradeRecipeData(UpgradeRecipeDataTable);
			WBP_MetropiaUpgradeTreeWidget->SetItemCatalogData(ItemCatalogDataTable);
			WBP_MetropiaUpgradeTreeWidget->ClearTree();
		}

		return;
	}

	RefreshUpwardItemList(ItemId);

	if (IsValid(WBP_MetropiaUpgradeTreeWidget))
	{
		WBP_MetropiaUpgradeTreeWidget->SetUpgradeRecipeData(UpgradeRecipeDataTable);
		WBP_MetropiaUpgradeTreeWidget->SetItemCatalogData(ItemCatalogDataTable);
		WBP_MetropiaUpgradeTreeWidget->ShowSingleItem(ItemId);
	}
}

bool UMetropiaUpgradeSpatial::IsItemUpgradeSource(FName ItemId) const
{
	if (!IsValid(UpgradeRecipeDataTable) || ItemId.IsNone())
	{
		return false;
	}

	for (const FName& RowName : UpgradeRecipeDataTable->GetRowNames())
	{
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RowName, TEXT("IsItemUpgradeSource"));
		if (Recipe && Recipe->SourceItemId == ItemId)
		{
			return true;
		}
	}

	return false;
}

void UMetropiaUpgradeSpatial::RefreshUpwardItemList(FName SelectedItemId)
{
	if (!IsValid(CommonListView_UpwardItemsListView))
	{
		return;
	}

	CommonListView_UpwardItemsListView->ClearListItems();
	CurrentSelectedUpperTierItem = nullptr;
	CurrentSelectedRecipeRowName = NAME_None;

	if (!IsValid(UpgradeRecipeDataTable))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaUpgradeSpatial::RefreshUpwardItemList : UpgradeRecipeDataTable is invalid"));
		return;
	}

	TArray<UUpgradeUpperTierItemObjectData*> ListItems;

	for (const FName& RowName : UpgradeRecipeDataTable->GetRowNames())
	{
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RowName, TEXT("RefreshUpwardItemList"));
		if (!Recipe || !IsRecipeRelatedToItem(*Recipe, SelectedItemId))
		{
			continue;
		}

		UUpgradeUpperTierItemObjectData* ListItem = NewObject<UUpgradeUpperTierItemObjectData>(this);
		if (!IsValid(ListItem))
		{
			continue;
		}

		ListItem->RecipeRowName = RowName;
		ListItem->SourceItemId = Recipe->SourceItemId;
		ListItem->ResultItemId = Recipe->ResultItemId;
		ListItem->OwnerUpgradeSpatial = this;
		ListItem->bCanCraft = CanCraftRecipe(RowName, *Recipe);
		ListItem->ResultTier = GetItemTier(Recipe->ResultItemId);
		ListItem->DisplayName = GetItemDisplayName(Recipe->ResultItemId);
		ListItem->ItemIcon = GetItemIcon(Recipe->ResultItemId);

		if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(Recipe->ResultItemId))
		{
			FillObjectDataFromCatalog(ListItem, *CatalogRow);
		}
		else if (const UInv_ItemComponent* ResultItemComponent = FindDefaultItemComponentFromActorClass(Recipe->ResultItemActorClass))
		{
			FillObjectDataFromManifest(ListItem, ResultItemComponent->GetItemManifest());
		}

		ListItems.Add(ListItem);
	}

	ListItems.Sort([](const UUpgradeUpperTierItemObjectData& A, const UUpgradeUpperTierItemObjectData& B)
	{
		if (A.bCanCraft != B.bCanCraft)
		{
			return A.bCanCraft && !B.bCanCraft;
		}

		if (A.ResultTier != B.ResultTier)
		{
			return A.ResultTier < B.ResultTier;
		}

		return A.ResultItemId.LexicalLess(B.ResultItemId);
	});

	for (UUpgradeUpperTierItemObjectData* ListItem : ListItems)
	{
		CommonListView_UpwardItemsListView->AddItem(ListItem);
	}
}

void UMetropiaUpgradeSpatial::RefreshDetailByItemId(FName ItemId)
{
	if (!IsValid(WBP_MetropiaUpgradeItemDetailWidget))
	{
		return;
	}

	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		FText RecipeDescription;
		if (const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeByResultItemId(ItemId))
		{
			RecipeDescription = Recipe->Description;
		}

		WBP_MetropiaUpgradeItemDetailWidget->SetItemDetailFromCatalogRow(*CatalogRow, RecipeDescription);
		return;
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		FText RecipeDescription;
		if (const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeByResultItemId(ItemId))
		{
			RecipeDescription = Recipe->Description;
		}

		WBP_MetropiaUpgradeItemDetailWidget->SetItemDetailFromManifest(ItemComponent->GetItemManifest(), ItemId, RecipeDescription);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("UMetropiaUpgradeSpatial::RefreshDetailByItemId : Could not find ResultItemActorClass for ItemId %s"), *ItemId.ToString());
	WBP_MetropiaUpgradeItemDetailWidget->SetItemDetail(ItemId);
}

/**
 * @brief	아이템을 클릭했을 때 데이터 테이블을 조회해 제작 상위 목록을 보여주는 함수
 * @details 
 *				row를 못찾으면 블루프린트 이름으로 나옵니다
 * @author	이창진
 * @param RecipeRowName 
 * @param FallbackItemId 
 * 
 * @note TAG : 업그레이드 상위 제작
 */
void UMetropiaUpgradeSpatial::RefreshDetailByRecipeRow(FName RecipeRowName, FName FallbackItemId)
{
	if (!IsValid(WBP_MetropiaUpgradeItemDetailWidget))
	{
		return;
	}

	const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeRow(RecipeRowName);
	if (!Recipe)
	{
		RefreshDetailByItemId(FallbackItemId);
		return;
	}

	const FName ResultItemId = !Recipe->ResultItemId.IsNone()
		? Recipe->ResultItemId
		: FallbackItemId;

	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ResultItemId))
	{
		WBP_MetropiaUpgradeItemDetailWidget->SetItemDetailFromCatalogRow(*CatalogRow, Recipe->Description);
		return;
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentFromActorClass(Recipe->ResultItemActorClass))
	{
		WBP_MetropiaUpgradeItemDetailWidget->SetItemDetailFromManifest(
			ItemComponent->GetItemManifest(),
			ResultItemId,
			Recipe->Description
		);
		return;
	}

	UE_LOG(LogTemp, Warning,
		TEXT("RefreshDetailByRecipeRow : ItemComponent not found. Recipe=%s, ResultItemId=%s, ActorClass=%s"),
		*RecipeRowName.ToString(),
		*ResultItemId.ToString(),
		Recipe->ResultItemActorClass ? *Recipe->ResultItemActorClass->GetName() : TEXT("None")
	);

	WBP_MetropiaUpgradeItemDetailWidget->SetItemDetail(ResultItemId);
}

bool UMetropiaUpgradeSpatial::IsRecipeRelatedToItem(const FInv_ItemUpgradeRecipeRow& Recipe, FName ItemId) const
{
	if (Recipe.SourceItemId == ItemId)
	{
		return true;
	}

	for (const FInv_UpgradeMaterial& Material : Recipe.Materials)
	{
		if (Material.ItemId == ItemId)
		{
			return true;
		}
	}

	return false;
}

bool UMetropiaUpgradeSpatial::CanCraftRecipe(FName RecipeRowName, const FInv_ItemUpgradeRecipeRow& Recipe) const
{
	const UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this);
	if (!IsValid(InventoryComponent))
	{
		return false;
	}

	const UInv_InventoryItem* SourceItem = FindSourceItemForRecipe(Recipe);
	if (!IsValid(SourceItem))
	{
		return false;
	}

	return InventoryComponent->CanUpgradeItem(SourceItem, RecipeRowName);
}

void UMetropiaUpgradeSpatial::HandleUpwardItemClicked(UObject* ItemObject)
{
	UUpgradeUpperTierItemObjectData* RecipeItem = Cast<UUpgradeUpperTierItemObjectData>(ItemObject);
	if (!IsValid(RecipeItem))
	{
		return;
	}

	CurrentSelectedUpperTierItem = RecipeItem;
	CurrentSelectedRecipeRowName = RecipeItem->RecipeRowName;
	CurrentViewedItemId = RecipeItem->ResultItemId;

	if (IsValid(CommonListView_UpwardItemsListView))
	{
		CommonListView_UpwardItemsListView->SetSelectedItem(ItemObject);
	}

	RefreshDetailByRecipeRow(RecipeItem->RecipeRowName, RecipeItem->ResultItemId);

	if (IsValid(WBP_MetropiaUpgradeTreeWidget))
	{
		WBP_MetropiaUpgradeTreeWidget->SetUpgradeRecipeData(UpgradeRecipeDataTable);
		WBP_MetropiaUpgradeTreeWidget->SetItemCatalogData(ItemCatalogDataTable);
		WBP_MetropiaUpgradeTreeWidget->ShowRecipe(RecipeItem->RecipeRowName);
	}
}

void UMetropiaUpgradeSpatial::HandleTreeNodeClicked(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return;
	}

	CurrentViewedItemId = ItemId;
	RefreshUpwardItemList(ItemId);
	RefreshDetailByItemId(ItemId);
}

void UMetropiaUpgradeSpatial::HandleUpgradeButtonClicked()
{
	TryStartSelectedRecipeUpgrade();
}

void UMetropiaUpgradeSpatial::TryStartSelectedRecipeUpgrade()
{
	if (CurrentSelectedRecipeRowName.IsNone())
	{
		return;
	}

	if (bUpgradeInProgress)
	{
		CancelUpgradeProcess(true);
	}

	StartUpgradeProcess(CurrentSelectedRecipeRowName);
}

void UMetropiaUpgradeSpatial::StartUpgradeProcess(FName RecipeRowName)
{
	const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeRow(RecipeRowName);
	if (!Recipe)
	{
		return;
	}

	if (UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this))
	{
		InventoryComponent->SetUpgradeRecipeTable(UpgradeRecipeDataTable);
	}

	if (!CanCraftRecipe(RecipeRowName, *Recipe))
	{
		PlaySelectedUpperTierSlotFailAnimation();
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	bUpgradeInProgress = true;
	PendingUpgradeRecipeRowName = RecipeRowName;
	UpgradeProcessElapsedTime = 0.0f;
	UpgradeProcessDuration = Recipe->UpgradeTime > 0.0f ? Recipe->UpgradeTime : FMath::Max(0.1f, DefaultUpgradeProcessDuration);

	SetUpgradeInteractionLocked(true);
	BP_OnUpgradeProcessStarted();

	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_ShowProcessWaiting(this, FText::FromString(TEXT("제작")));
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(this, 0.0f, FMath::CeilToInt(UpgradeProcessDuration));

	const float TimerInterval = FMath::Max(0.01f, UpgradeProcessTickInterval);
	World->GetTimerManager().SetTimer(
		UpgradeProcessTimerHandle,
		this,
		&ThisClass::UpdateUpgradeProcess,
		TimerInterval,
		true
	);
}

void UMetropiaUpgradeSpatial::UpdateUpgradeProcess()
{
	if (!bUpgradeInProgress)
	{
		return;
	}

	const float TimerInterval = FMath::Max(0.01f, UpgradeProcessTickInterval);
	UpgradeProcessElapsedTime += TimerInterval;

	const float Percent = UpgradeProcessDuration > 0.0f ? UpgradeProcessElapsedTime / UpgradeProcessDuration : 1.0f;
	const float RemainingTime = FMath::Max(0.0f, UpgradeProcessDuration - UpgradeProcessElapsedTime);
	
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(this, Percent, FMath::CeilToInt(RemainingTime));

	if (UpgradeProcessElapsedTime >= UpgradeProcessDuration)
	{
		CompleteUpgradeProcess();
	}
}

/**
 *	@brief	업그레이드 프로세스가 성공적으로 끝났을 때 실행될 함수
 *	@author		이창진
 *	
*	@note	TAG : 업그레이드 완성
 */
void UMetropiaUpgradeSpatial::CompleteUpgradeProcess()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpgradeProcessTimerHandle);
	}

	const FName CompletedRecipeRowName = PendingUpgradeRecipeRowName;
	const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeRow(CompletedRecipeRowName);
	UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this);
	UInv_InventoryItem* SourceItem = Recipe ? FindSourceItemForRecipe(*Recipe) : nullptr;

	if (!Recipe || !IsValid(InventoryComponent) || !IsValid(SourceItem) ||
		!InventoryComponent->CanUpgradeItem(SourceItem, CompletedRecipeRowName))
	{
		PlaySelectedUpperTierSlotFailAnimation();
		CancelUpgradeProcess(true);
		return;
	}
	
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(this, 1.0f, 0);

	InventoryComponent->Server_RequestUpgrade(SourceItem, CompletedRecipeRowName);
	CancelUpgradeProcess(true);
	RefreshCurrentUpgradeViewAfterInventoryChanged();
}

void UMetropiaUpgradeSpatial::CancelUpgradeProcess(bool bHideProcessWidget)
{
	const bool bWasUpgradeInProgress = bUpgradeInProgress;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpgradeProcessTimerHandle);
	}

	if (bHideProcessWidget)
	{
		UMetropiaWidgetFunctionLibrary::UBattleMainWidget_HideProcessWaiting(this);
	}

	if (bWasUpgradeInProgress)
	{
		SetUpgradeInteractionLocked(false);
		BP_OnUpgradeProcessFinished();
	}

	bUpgradeInProgress = false;
	PendingUpgradeRecipeRowName = NAME_None;
	UpgradeProcessElapsedTime = 0.0f;
	UpgradeProcessDuration = 0.0f;
}

void UMetropiaUpgradeSpatial::PlaySelectedUpperTierSlotFailAnimation()
{
	if (!IsValid(CommonListView_UpwardItemsListView) || !IsValid(CurrentSelectedUpperTierItem))
	{
		return;
	}

	UUserWidget* EntryWidget = CommonListView_UpwardItemsListView->GetEntryWidgetFromItem(CurrentSelectedUpperTierItem);
	UUpgradeUpperTierItemSlotWidget* SlotWidget = Cast<UUpgradeUpperTierItemSlotWidget>(EntryWidget);
	if (IsValid(SlotWidget))
	{
		SlotWidget->PlayCannotCraftAnimation();
	}
}

void UMetropiaUpgradeSpatial::RefreshCurrentUpgradeViewAfterInventoryChanged()
{
	if (CurrentViewedItemId.IsNone())
	{
		return;
	}

	RefreshUpwardItemList(CurrentViewedItemId);
	RefreshDetailByItemId(CurrentViewedItemId);
}

void UMetropiaUpgradeSpatial::SetUpgradeInteractionLocked(bool bLocked)
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->SetIgnoreMoveInput(bLocked);
	PlayerController->SetIgnoreLookInput(bLocked);

	ACharacter* Character = Cast<ACharacter>(PlayerController->GetPawn());
	if (!IsValid(Character))
	{
		return;
	}

	UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement();
	if (!IsValid(MovementComponent))
	{
		return;
	}

	if (bLocked)
	{
		MovementComponent->DisableMovement();
	}
	else
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
	}
}

FName UMetropiaUpgradeSpatial::GetItemIdFromInventoryItem(const UInv_InventoryItem* InventoryItem) const
{
	if (!IsValid(InventoryItem))
	{
		return NAME_None;
	}

	const FInv_ItemIdentityFragment* IdentityFragment = 
		InventoryItem->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>();

	if (!IdentityFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetItemIdFromInventoryItem : Identity Fragment is missing."));
		return NAME_None;
	}

	if (IdentityFragment->GetItemId().IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("GetItemIdFromInventoryItem : Identity Fragment exists, but ItemId is None."));
		return NAME_None;
	}

	return IdentityFragment->GetItemId();
}

const FInv_ItemCatalogRow* UMetropiaUpgradeSpatial::FindItemCatalogRow(FName ItemId) const
{
	if (!IsValid(ItemCatalogDataTable) || ItemId.IsNone())
	{
		return nullptr;
	}

	return ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(
		ItemId,
		TEXT("UMetropiaUpgradeSpatial::FindItemCatalogRow"),
		false
	);
}

const FInv_ItemUpgradeRecipeRow* UMetropiaUpgradeSpatial::FindRecipeRow(FName RecipeRowName) const
{
	if (!IsValid(UpgradeRecipeDataTable) || RecipeRowName.IsNone())
	{
		return nullptr;
	}

	return UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RecipeRowName, TEXT("FindRecipeRow"));
}

const FInv_ItemUpgradeRecipeRow* UMetropiaUpgradeSpatial::FindRecipeByResultItemId(FName ItemId) const
{
	if (!IsValid(UpgradeRecipeDataTable) || ItemId.IsNone())
	{
		return nullptr;
	}

	for (const FName& RowName : UpgradeRecipeDataTable->GetRowNames())
	{
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RowName, TEXT("FindRecipeByResultItemId"));
		if (Recipe && Recipe->ResultItemId == ItemId)
		{
			return Recipe;
		}
	}

	return nullptr;
}

const UInv_ItemComponent* UMetropiaUpgradeSpatial::FindDefaultItemComponentByItemId(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return nullptr;
	}

	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		if (CatalogRow->ItemActorClass)
		{
			if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentFromActorClass(CatalogRow->ItemActorClass))
			{
				return ItemComponent;
			}
		}
	}

	if (!IsValid(UpgradeRecipeDataTable))
	{
		return nullptr;
	}

	for (const FName& RowName : UpgradeRecipeDataTable->GetRowNames())
	{
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RowName, TEXT("FindDefaultItemComponentByItemId"));
		if (!Recipe || Recipe->ResultItemId != ItemId)
		{
			continue;
		}

		if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentFromActorClass(Recipe->ResultItemActorClass))
		{
			return ItemComponent;
		}
	}

	return nullptr;
}

const UInv_ItemComponent* UMetropiaUpgradeSpatial::FindDefaultItemComponentFromActorClass(TSubclassOf<AActor> ActorClass) const
{
	if (!ActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("FindDefaultItemComponentFromActorClass : ActorClass is null"));
		return nullptr;
	}

	const AMetropiaItemActor* DefaultItemActor = Cast<AMetropiaItemActor>(ActorClass->GetDefaultObject());
	if (!IsValid(DefaultItemActor))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("FindDefaultItemComponentFromActorClass : Class is not AMetropiaItemActor. Class=%s"),
			*ActorClass->GetName()
		);
		return nullptr;
	}

	const UInv_ItemComponent* ItemComponent = DefaultItemActor->GetItemComponent();
	if (!IsValid(ItemComponent))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("FindDefaultItemComponentFromActorClass : ItemComponent is invalid. Class=%s"),
			*ActorClass->GetName()
		);
		return nullptr;
	}

	return ItemComponent;
}

UInv_InventoryItem* UMetropiaUpgradeSpatial::FindSourceItemForRecipe(const FInv_ItemUpgradeRecipeRow& Recipe) const
{
	if (Recipe.SourceItemId.IsNone())
	{
		return nullptr;
	}

	UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this);
	if (!IsValid(InventoryComponent))
	{
		return nullptr;
	}

	if (IsValid(CurrentInventoryItem) &&
		InventoryComponent->ContainsItem(CurrentInventoryItem) &&
		InventoryComponent->GetItemId(CurrentInventoryItem) == Recipe.SourceItemId)
	{
		return CurrentInventoryItem;
	}

	return InventoryComponent->FindFirstItemById(Recipe.SourceItemId);
}

UTexture2D* UMetropiaUpgradeSpatial::GetItemIcon(FName ItemId) const
{
	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		if (!CatalogRow->IconTexture.IsNull())
		{
			if (UTexture2D* CatalogIcon = CatalogRow->IconTexture.LoadSynchronous())
			{
				return CatalogIcon;
			}
		}

		if (UTexture2D* IconIdTexture = UMetropiaBlueprintFunctionLibrary::LoadCatalogIconFromIconId(CatalogRow->IconId))
		{
			return IconIdTexture;
		}
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		const FInv_ItemManifest Manifest = ItemComponent->GetItemManifest();
		const FInv_ImageFragment* IconFragment = Manifest.GetFragmentOfTypeWithTag<FInv_ImageFragment>(FragmentTags::IconFragment);
		if (!IconFragment)
		{
			IconFragment = Manifest.GetFragmentOfType<FInv_ImageFragment>();
		}

		if (IconFragment)
		{
			return IconFragment->GetIcon();
		}
	}

	return nullptr;
}

UInv_ItemDescription* UMetropiaUpgradeSpatial::GetHoveredItemDescription()
{
	if (IsValid(HoveredItemDescription))
	{
		return HoveredItemDescription;
	}

	if (!ItemDescriptionClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaUpgradeSpatial::GetHoveredItemDescription : ItemDescriptionClass is not set."));
		return nullptr;
	}

	HoveredItemDescription = CreateWidget<UInv_ItemDescription>(GetOwningPlayer(), ItemDescriptionClass);
	if (!IsValid(HoveredItemDescription))
	{
		return nullptr;
	}

	HoveredItemDescription->SetAlignmentInViewport(FVector2D::ZeroVector);
	HoveredItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	HoveredItemDescription->AddToViewport(9999);
	return HoveredItemDescription;
}

void UMetropiaUpgradeSpatial::SetHoveredItemDescriptionSizeAndPosition(UInv_ItemDescription* Description) const
{
	if (!IsValid(Description))
	{
		return;
	}

	FVector2D DescriptionSize = Description->GetBoxSize();
	if (DescriptionSize.X <= 1.0f || DescriptionSize.Y <= 1.0f)
	{
		DescriptionSize = Description->GetDesiredSize();
	}

	if (DescriptionSize.X <= 1.0f || DescriptionSize.Y <= 1.0f)
	{
		DescriptionSize = FVector2D(420.0f, 260.0f);
	}

	const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	const float PaddingValue = HoveredItemDescriptionViewportPadding;

	FVector2D DesiredPosition = MousePosition + HoveredItemDescriptionRightSideOffset;

	if (bFlipHoveredItemDescriptionVertically &&
		DesiredPosition.Y + DescriptionSize.Y + PaddingValue > ViewportSize.Y)
	{
		DesiredPosition.Y = MousePosition.Y - DescriptionSize.Y - HoveredItemDescriptionRightSideOffset.Y;
	}

	if (bFlipHoveredItemDescriptionHorizontally &&
		DesiredPosition.X + DescriptionSize.X + PaddingValue > ViewportSize.X)
	{
		DesiredPosition.X = MousePosition.X - DescriptionSize.X - HoveredItemDescriptionRightSideOffset.X;
	}

	const float MaxX = FMath::Max(PaddingValue, ViewportSize.X - DescriptionSize.X - PaddingValue);
	const float MaxY = FMath::Max(PaddingValue, ViewportSize.Y - DescriptionSize.Y - PaddingValue);
	DesiredPosition.X = FMath::Clamp(DesiredPosition.X, PaddingValue, MaxX);
	DesiredPosition.Y = FMath::Clamp(DesiredPosition.Y, PaddingValue, MaxY);

	Description->SetDesiredSizeInViewport(DescriptionSize);
	Description->SetPositionInViewport(DesiredPosition, false);
}

bool UMetropiaUpgradeSpatial::TryAssimilateDescriptionFromManifest(FName ItemId, UInv_ItemDescription* Description) const
{
	if (ItemId.IsNone() || !IsValid(Description))
	{
		return false;
	}

	const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId);
	if (!IsValid(ItemComponent))
	{
		return false;
	}

	ItemComponent->GetItemManifest().AssimilateInventoryFragments(Description);
	return true;
}

bool UMetropiaUpgradeSpatial::TryApplyDescriptionFromCatalog(FName ItemId, UInv_ItemDescription* Description) const
{
	if (ItemId.IsNone() || !IsValid(Description))
	{
		return false;
	}

	const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId);
	if (!CatalogRow)
	{
		return false;
	}

	const FText NameText = CatalogRow->DisplayName.IsEmpty()
		? FText::FromName(ItemId)
		: CatalogRow->DisplayName;

	const FText DescriptionText = CatalogRow->Description.IsEmpty()
		? FText::FromString(TEXT("아이템 내용"))
		: CatalogRow->Description;

	ApplyCatalogDescriptionText(
		Description,
		NameText,
		UMetropiaBlueprintFunctionLibrary::MakeCatalogTypeText(*CatalogRow),
		UMetropiaBlueprintFunctionLibrary::MakeCatalogEffectText(*CatalogRow),
		CatalogRow->MaxStackCount,
		DescriptionText,
		GetItemIcon(ItemId)
	);

	return true;
}

void UMetropiaUpgradeSpatial::ApplyCatalogDescriptionText(
	UInv_ItemDescription* Description,
	const FText& NameText,
	const FText& TypeText,
	const FText& EffectText,
	int32 MaxStackCount,
	const FText& DescriptionText,
	UTexture2D* IconTexture
) const
{
	if (!IsValid(Description))
	{
		return;
	}

	Description->ApplyFunction(
		[NameText, TypeText, EffectText, MaxStackCount, DescriptionText, IconTexture](UInv_CompositeBase* Widget)
		{
			if (!IsValid(Widget))
			{
				return;
			}

			const FGameplayTag FragmentTag = Widget->GetFragmentTag();

			if (FragmentTag == FragmentTags::ItemNameFragment)
			{
				if (UInv_Leaf_Text* TextLeaf = Cast<UInv_Leaf_Text>(Widget))
				{
					TextLeaf->SetText(NameText);
					TextLeaf->Expand();
				}
				return;
			}

			if (FragmentTag == FragmentTags::IconFragment)
			{
				if (IsValid(IconTexture))
				{
					if (UInv_Leaf_Image* ImageLeaf = Cast<UInv_Leaf_Image>(Widget))
					{
						ImageLeaf->SetImage(IconTexture);
						ImageLeaf->SetBoxSize(FVector2D(96.0f, 96.0f));
						ImageLeaf->Expand();
					}
				}
				return;
			}

			if (FragmentTag == FragmentTags::ItemTypeFragment)
			{
				if (UInv_Leaf_Text* TextLeaf = Cast<UInv_Leaf_Text>(Widget))
				{
					TextLeaf->SetText(TypeText);
					TextLeaf->Expand();
				}
				return;
			}

			if (FragmentTag == FragmentTags::PrimaryStatFragment)
			{
				if (UInv_Leaf_Text* TextLeaf = Cast<UInv_Leaf_Text>(Widget))
				{
					TextLeaf->SetText(EffectText);
					TextLeaf->Expand();
				}
				else if (UInv_Leaf_LabeledValue* LabeledValueLeaf = Cast<UInv_Leaf_LabeledValue>(Widget))
				{
					LabeledValueLeaf->SetText_Label(FText::FromString(TEXT("Effect")), false);
					LabeledValueLeaf->SetText_Value(EffectText, false);
					LabeledValueLeaf->Expand();
				}
				return;
			}

			if (FragmentTag == FragmentTags::StackableFragment)
			{
				if (UInv_Leaf_LabeledValue* LabeledValueLeaf = Cast<UInv_Leaf_LabeledValue>(Widget))
				{
					LabeledValueLeaf->SetText_Label(FText::FromString(TEXT("최대 중첩 수량")), false);
					LabeledValueLeaf->SetText_Value(FText::AsNumber(MaxStackCount), false);
					LabeledValueLeaf->Expand();
				}
				return;
			}

			if (FragmentTag == FragmentTags::FlavorTextFragment)
			{
				if (UInv_Leaf_Text* TextLeaf = Cast<UInv_Leaf_Text>(Widget))
				{
					TextLeaf->SetText(DescriptionText);
					TextLeaf->Expand();
				}
			}
		}
	);
}

void UMetropiaUpgradeSpatial::FillObjectDataFromCatalog(UUpgradeUpperTierItemObjectData* ListItem, const FInv_ItemCatalogRow& CatalogRow) const
{
	if (!IsValid(ListItem))
	{
		return;
	}

	if (!CatalogRow.ItemId.IsNone())
	{
		ListItem->ResultItemId = CatalogRow.ItemId;
	}

	ListItem->ResultTier = CatalogRow.Tier;
	ListItem->DisplayName = CatalogRow.DisplayName.IsEmpty()
		? FText::FromName(ListItem->ResultItemId)
		: CatalogRow.DisplayName;
	ListItem->ItemIcon = GetItemIcon(ListItem->ResultItemId);
}

void UMetropiaUpgradeSpatial::FillObjectDataFromManifest(UUpgradeUpperTierItemObjectData* ListItem, const FInv_ItemManifest& Manifest) const
{
	if (!IsValid(ListItem))
	{
		return;
	}

	if (const FInv_ItemIdentityFragment* IdentityFragment = Manifest.GetFragmentOfType<FInv_ItemIdentityFragment>())
	{
		if (!IdentityFragment->GetItemId().IsNone())
		{
			ListItem->ResultItemId = IdentityFragment->GetItemId();
		}

		ListItem->ResultTier = IdentityFragment->GetTier();
	}

	if (const FInv_TextFragment* NameFragment = Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::ItemNameFragment))
	{
		ListItem->DisplayName = NameFragment->GetText();
	}

	const FInv_ImageFragment* IconFragment = Manifest.GetFragmentOfTypeWithTag<FInv_ImageFragment>(FragmentTags::IconFragment);
	if (!IconFragment)
	{
		IconFragment = Manifest.GetFragmentOfType<FInv_ImageFragment>();
	}

	if (IconFragment)
	{
		ListItem->ItemIcon = IconFragment->GetIcon();
	}
}

int32 UMetropiaUpgradeSpatial::GetOwnedItemCount_Implementation(FName ItemId) const
{
	const UInv_InventoryComponent* InventoryComponent = UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(this);
	return IsValid(InventoryComponent)
		? InventoryComponent->CountItemsById(ItemId)
		: 0;
}

FText UMetropiaUpgradeSpatial::GetItemDisplayName_Implementation(FName ItemId) const
{
	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		if (!CatalogRow->DisplayName.IsEmpty())
		{
			return CatalogRow->DisplayName;
		}
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		if (const FInv_TextFragment* NameFragment = ItemComponent->GetItemManifest().GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::ItemNameFragment))
		{
			return NameFragment->GetText();
		}
	}

	return FText::FromName(ItemId);
}

int32 UMetropiaUpgradeSpatial::GetItemTier_Implementation(FName ItemId) const
{
	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		return CatalogRow->Tier;
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		if (const FInv_ItemIdentityFragment* IdentityFragment = ItemComponent->GetItemManifest().GetFragmentOfType<FInv_ItemIdentityFragment>())
		{
			return IdentityFragment->GetTier();
		}
	}

	return 0;
}
