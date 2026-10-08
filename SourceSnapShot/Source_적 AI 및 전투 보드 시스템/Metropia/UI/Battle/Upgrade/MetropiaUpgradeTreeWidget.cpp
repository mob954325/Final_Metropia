#include "MetropiaUpgradeTreeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "CommonTreeView.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Misc/Paths.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Upgrade/Inv_ItemUpgradeTypes.h"

void UMetropiaUpgradeTreeWidget::AddOrMergeChildItem(TArray<TPair<FName, int32>>& ChildItems, FName ItemId, int32 Count)
{
	if (ItemId.IsNone() || Count <= 0)
	{
		return;
	}

	for (TPair<FName, int32>& ChildItem : ChildItems)
	{
		if (ChildItem.Key == ItemId)
		{
			ChildItem.Value += Count;
			return;
		}
	}

	ChildItems.Emplace(ItemId, Count);
}

UTexture2D* UMetropiaUpgradeTreeWidget::LoadCatalogIconFromDirectory(FName IconId, const FString& DirectoryPath)
{
	FString CleanIconName = IconId.ToString().TrimStartAndEnd();
	if (CleanIconName.IsEmpty() || DirectoryPath.IsEmpty())
	{
		return nullptr;
	}

	CleanIconName.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanIconName.RemoveFromStart(TEXT("/"));

	const FString Extension = FPaths::GetExtension(CleanIconName);
	if (!Extension.IsEmpty())
	{
		CleanIconName.LeftChopInline(Extension.Len() + 1);
	}

	const FString AssetName = FPaths::GetBaseFilename(CleanIconName);
	if (AssetName.IsEmpty())
	{
		return nullptr;
	}

	const FString ObjectPath = FString::Printf(TEXT("%s/%s.%s"), *DirectoryPath, *CleanIconName, *AssetName);
	return LoadObject<UTexture2D>(nullptr, *ObjectPath);
}

UTexture2D* UMetropiaUpgradeTreeWidget::LoadCatalogIconFromIconId(FName IconId)
{
	if (IconId.IsNone())
	{
		return nullptr;
	}

	static const FString IconDirectories[] =
	{
		TEXT("/Game/Assets/UI/Battle"),
		TEXT("/Game/Assets/UI/Business/ItemIcon"),
		TEXT("/Game/Assets/UI/Inventory/ItemIcon")
	};

	for (const FString& IconDirectory : IconDirectories)
	{
		if (UTexture2D* IconTexture = LoadCatalogIconFromDirectory(IconId, IconDirectory))
		{
			return IconTexture;
		}
	}

	return nullptr;
}

void UMetropiaUpgradeTreeWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureCanvasLayers();
}

void UMetropiaUpgradeTreeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (InteractiveNodes.Num() == 0 || !FSlateApplication::IsInitialized())
	{
		return;
	}

	const FVector2D LocalMousePosition = MyGeometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
	UpdateHoveredInteractiveNode(FindInteractiveNodeAtLocalPosition(LocalMousePosition));
}

void UMetropiaUpgradeTreeWidget::SetUpgradeRecipeData(UDataTable* InUpgradeRecipeDataTable)
{
	UpgradeRecipeDataTable = InUpgradeRecipeDataTable;
}

void UMetropiaUpgradeTreeWidget::SetItemCatalogData(UDataTable* InItemCatalogDataTable)
{
	ItemCatalogDataTable = InItemCatalogDataTable;
}

FReply UMetropiaUpgradeTreeWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	const FVector2D LocalMousePosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FName ClickedItemId = FindInteractiveNodeAtLocalPosition(LocalMousePosition);

	if (!ClickedItemId.IsNone())
	{
		OnTreeNodeClicked.Broadcast(ClickedItemId);
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMetropiaUpgradeTreeWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D LocalMousePosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	UpdateHoveredInteractiveNode(FindInteractiveNodeAtLocalPosition(LocalMousePosition));
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UMetropiaUpgradeTreeWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	UpdateHoveredInteractiveNode(NAME_None);
}

void UMetropiaUpgradeTreeWidget::ShowSingleItem(FName ItemId)
{
	ClearTree();
	EnsureCanvasLayers();

	if (ItemId.IsNone() || !IsValid(CanvasPanel_NodeLayer))
	{
		return;
	}

	UWidget* NodeWidget = CreateNodeWidget(
		ItemId,
		1,
		FindRecipeByResultItemId(ItemId) != nullptr,
		true
	);

	if (!IsValid(NodeWidget))
	{
		return;
	}

	UCanvasPanelSlot* NodeSlot = CanvasPanel_NodeLayer->AddChildToCanvas(NodeWidget);
	if (!NodeSlot)
	{
		return;
	}

	const float LocalWidth = GetCachedGeometry().GetLocalSize().X;
	const float TargetWidth = LocalWidth > 1.0f ? LocalWidth : DesiredTreeWidth;
	NodeSlot->SetAlignment(FVector2D::ZeroVector);
	NodeSlot->SetAutoSize(false);
	const FVector2D NodePosition((TargetWidth - NodeSize.X) * 0.5f, TopReservedHeight + TreePadding);
	NodeSlot->SetPosition(NodePosition);
	NodeSlot->SetSize(NodeSize);

	InteractiveNodes.Add({ ItemId, NodePosition, NodeSize });
}

/**
 * @brief	아이템 업그레이드 조합식 트리를 그리는 함수
 * @author	이창진
 * @param RecipeRowName 
 * @note	TAG : 아이템 업그레이드 조합식 트리
 */
void UMetropiaUpgradeTreeWidget::ShowRecipe(FName RecipeRowName)
{
	ClearTree();
	EnsureCanvasLayers();

	if (RecipeRowName.IsNone())
	{
		return;
	}

	const FInv_ItemUpgradeRecipeRow* RootRecipe = FindRecipeRow(RecipeRowName);
	if (!RootRecipe || RootRecipe->ResultItemId.IsNone())
	{
		return;
	}

	TFunction<TSharedPtr<FMetropiaUpgradeTreeVisualNode>(FName, int32, int32, TSet<FName>&)> BuildNode;
	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&, const FInv_ItemUpgradeRecipeRow&, TSet<FName>&)> BuildChildren;

	BuildChildren = [this, &BuildNode](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ParentNode, const FInv_ItemUpgradeRecipeRow& Recipe, TSet<FName>& Visiting)
	{
		if (!ParentNode.IsValid() || ParentNode->Depth >= MaxTreeDepth)
		{
			return;
		}

		TArray<TPair<FName, int32>> ChildItems;
		AddOrMergeChildItem(ChildItems, Recipe.SourceItemId, 1);

		for (const FInv_UpgradeMaterial& Material : Recipe.Materials)
		{
			AddOrMergeChildItem(ChildItems, Material.ItemId, Material.Count);
		}

		for (const TPair<FName, int32>& ChildItem : ChildItems)
		{
			TSharedPtr<FMetropiaUpgradeTreeVisualNode> ChildNode = BuildNode(
				ChildItem.Key,
				ChildItem.Value,
				ParentNode->Depth + 1,
				Visiting
			);

			if (ChildNode.IsValid())
			{
				ParentNode->Children.Add(ChildNode);
			}
		}
	};

	BuildNode = [this, &BuildChildren](FName ItemId, int32 Count, int32 Depth, TSet<FName>& Visiting) -> TSharedPtr<FMetropiaUpgradeTreeVisualNode>
	{
		if (ItemId.IsNone())
		{
			return nullptr;
		}

		TSharedPtr<FMetropiaUpgradeTreeVisualNode> Node = MakeShared<FMetropiaUpgradeTreeVisualNode>();
		Node->ItemId = ItemId;
		Node->Count = FMath::Max(1, Count);
		Node->Depth = Depth;

		const FInv_ItemUpgradeRecipeRow* Recipe = FindRecipeByResultItemId(ItemId, &Node->RecipeRowName);
		Node->bHasRecipe = Recipe != nullptr;

		if (Recipe && Depth < MaxTreeDepth && !Visiting.Contains(ItemId))
		{
			Visiting.Add(ItemId);
			BuildChildren(Node, *Recipe, Visiting);
			Visiting.Remove(ItemId);
		}

		return Node;
	};

	TSharedPtr<FMetropiaUpgradeTreeVisualNode> RootNode = MakeShared<FMetropiaUpgradeTreeVisualNode>();
	RootNode->ItemId = RootRecipe->ResultItemId;
	RootNode->RecipeRowName = RecipeRowName;
	RootNode->Depth = 0;
	RootNode->Count = 1;
	RootNode->bHasRecipe = true;

	TSet<FName> Visiting;
	Visiting.Add(RootNode->ItemId);
	BuildChildren(RootNode, *RootRecipe, Visiting);

	TFunction<int32(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&)> CalculateLeafCount;
	CalculateLeafCount = [&CalculateLeafCount](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node) -> int32
	{
		if (!Node.IsValid() || Node->Children.Num() == 0)
		{
			if (Node.IsValid())
			{
				Node->LeafCount = 1;
			}
			return 1;
		}

		int32 LeafCount = 0;
		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			LeafCount += CalculateLeafCount(ChildNode);
		}

		Node->LeafCount = FMath::Max(1, LeafCount);
		return Node->LeafCount;
	};

	int32 LeafCursor = 0;
	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&)> AssignPositions;
	AssignPositions = [this, &AssignPositions, &LeafCursor](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node)
	{
		if (!Node.IsValid())
		{
			return;
		}

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			AssignPositions(ChildNode);
		}

		if (Node->Children.Num() == 0)
		{
			Node->Position.X = LeafCursor * (NodeSize.X + HorizontalGap);
			++LeafCursor;
		}
		else
		{
			const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& FirstChild = Node->Children[0];
			const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& LastChild = Node->Children.Last();
			Node->Position.X = (FirstChild->Position.X + LastChild->Position.X) * 0.5f;
		}

		Node->Position.Y = TopReservedHeight + Node->Depth * LevelSpacing;
	};

	CalculateLeafCount(RootNode);
	AssignPositions(RootNode);

	// 트리의 중앙 정렬을 위한 로직 
	// ================================================================================
	float MinX = TNumericLimits<float>::Max();
	float MinY = TNumericLimits<float>::Max();
	float MaxX = -TNumericLimits<float>::Max();
	float MaxY = -TNumericLimits<float>::Max();

	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&)> MeasureBounds;
	MeasureBounds = [this, &MeasureBounds, &MinX, &MinY, &MaxX, &MaxY](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node)
	{
		if (!Node.IsValid())
		{
			return;
		}

		MinX = FMath::Min(MinX, Node->Position.X);
		MinY = FMath::Min(MinY, Node->Position.Y);
		MaxX = FMath::Max(MaxX, Node->Position.X + NodeSize.X);
		MaxY = FMath::Max(MaxY, Node->Position.Y + NodeSize.Y);

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			MeasureBounds(ChildNode);
		}
	};

	MeasureBounds(RootNode);

	const float ContentWidth = FMath::Max(NodeSize.X, MaxX - MinX);
	const float ContentHeight = FMath::Max(NodeSize.Y, MaxY - MinY);

	FVector2D CanvasSize = FVector2D::ZeroVector;

	if (IsValid(CanvasPanel_TreeRoot))
	{
		CanvasSize = CanvasPanel_TreeRoot->GetCachedGeometry().GetLocalSize();
	}

	if (CanvasSize.X <= 1.0f || CanvasSize.Y <= 1.0f)
	{
		CanvasSize = GetCachedGeometry().GetLocalSize();
	}

	// Geometry가 아직 안 잡힌 첫 프레임 방어용
	if (CanvasSize.X <= 1.0f)
	{
		CanvasSize.X = DesiredTreeWidth;
	}

	if (CanvasSize.Y <= 1.0f)
	{
		CanvasSize.Y = 320.0f;
	}

	const float AvailableLeft = TreePadding;
	const float AvailableTop = TopReservedHeight + TreePadding;
	const float AvailableWidth = FMath::Max(0.0f, CanvasSize.X - TreePadding * 2.0f);
	const float AvailableHeight = FMath::Max(0.0f, CanvasSize.Y - TopReservedHeight - TreePadding * 2.0f);

	const float OffsetX = AvailableLeft + FMath::Max(0.0f, AvailableWidth - ContentWidth) * 0.5f - MinX;
	const float OffsetY = AvailableTop + FMath::Max(0.0f, AvailableHeight - ContentHeight) * 0.5f - MinY;

	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&)> ApplyOffset;
	ApplyOffset = [&ApplyOffset, OffsetX, OffsetY](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node)
	{
		if (!Node.IsValid())
		{
			return;
		}

		Node->Position.X += OffsetX;
		Node->Position.Y += OffsetY;

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			ApplyOffset(ChildNode);
		}
	};

	ApplyOffset(RootNode);
	// 여기까지 중앙정렬을 위한 로직 
	// ================================================================================

	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&)> DrawConnections;
	DrawConnections = [this, &DrawConnections](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node)
	{
		if (!Node.IsValid() || Node->Children.Num() == 0)
		{
			return;
		}

		TArray<FVector2D> ChildCenterTopList;
		ChildCenterTopList.Reserve(Node->Children.Num());

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			if (ChildNode.IsValid())
			{
				ChildCenterTopList.Add(ChildNode->Position + ChildLineAnchorOffset);
			}
		}

		AddOrthogonalConnection(
			Node->Position + ParentLineAnchorOffset,
			ChildCenterTopList
		);

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			DrawConnections(ChildNode);
		}
	};

	TFunction<void(const TSharedPtr<FMetropiaUpgradeTreeVisualNode>&, bool)> DrawNodes;
	DrawNodes = [this, &DrawNodes](const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& Node, bool bIsRoot)
	{
		if (!Node.IsValid() || !IsValid(CanvasPanel_NodeLayer))
		{
			return;
		}

		UWidget* NodeWidget = CreateNodeWidget(Node->ItemId, Node->Count, Node->bHasRecipe, bIsRoot);
		if (IsValid(NodeWidget))
		{
			if (UCanvasPanelSlot* NodeSlot = CanvasPanel_NodeLayer->AddChildToCanvas(NodeWidget))
			{
				NodeSlot->SetAlignment(FVector2D::ZeroVector);
				NodeSlot->SetAutoSize(false);
				NodeSlot->SetPosition(Node->Position);
				NodeSlot->SetSize(NodeSize);

				InteractiveNodes.Add({ Node->ItemId, Node->Position, NodeSize });
			}
		}

		for (const TSharedPtr<FMetropiaUpgradeTreeVisualNode>& ChildNode : Node->Children)
		{
			DrawNodes(ChildNode, false);
		}
	};

	DrawConnections(RootNode);
	DrawNodes(RootNode, true);
}

void UMetropiaUpgradeTreeWidget::ClearTree()
{
	//if (IsValid(CommonTreeView_ItemTreeView))
	//{
	//	CommonTreeView_ItemTreeView->ClearListItems();
	//}

	ClearVisualLayers();
}

void UMetropiaUpgradeTreeWidget::EnsureCanvasLayers()
{
	// if (IsValid(CommonTreeView_ItemTreeView))
	// {
	// 	CommonTreeView_ItemTreeView->ClearListItems();
	// 	CommonTreeView_ItemTreeView->SetVisibility(ESlateVisibility::Collapsed);
	// }

	if (!IsValid(WidgetTree))
	{
		return;
	}

	if (IsValid(CanvasPanel_TreeRoot))
	{
		CanvasPanel_TreeRoot->SetVisibility(ESlateVisibility::Visible);
		CanvasPanel_TreeRoot->SetClipping(EWidgetClipping::ClipToBounds);
	}

	if (!IsValid(CanvasPanel_TreeRoot))
	{
		CanvasPanel_TreeRoot = WidgetTree->ConstructWidget<UCanvasPanel>(
			UCanvasPanel::StaticClass(),
			TEXT("CanvasPanel_TreeRoot_Runtime")
		);
		CanvasPanel_TreeRoot->SetVisibility(ESlateVisibility::Visible);
		CanvasPanel_TreeRoot->SetClipping(EWidgetClipping::ClipToBounds);

		UWidget* ExistingRootWidget = WidgetTree->RootWidget;
		if (UPanelWidget* RootPanel = Cast<UPanelWidget>(ExistingRootWidget))
		{
			UPanelSlot* AddedSlot = RootPanel->AddChild(CanvasPanel_TreeRoot);
			if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(AddedSlot))
			{
				OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
				OverlaySlot->SetVerticalAlignment(VAlign_Fill);
				OverlaySlot->SetPadding(FMargin(0.0f));
			}
		}
		else if (IsValid(ExistingRootWidget))
		{
			UOverlay* RuntimeOverlay = WidgetTree->ConstructWidget<UOverlay>(
				UOverlay::StaticClass(),
				TEXT("Overlay_TreeRoot_Runtime")
			);

			WidgetTree->RootWidget = RuntimeOverlay;
			RuntimeOverlay->AddChildToOverlay(ExistingRootWidget);
			if (UOverlaySlot* TreeRootOverlaySlot = RuntimeOverlay->AddChildToOverlay(CanvasPanel_TreeRoot))
			{
				TreeRootOverlaySlot->SetHorizontalAlignment(HAlign_Fill);
				TreeRootOverlaySlot->SetVerticalAlignment(VAlign_Fill);
				TreeRootOverlaySlot->SetPadding(FMargin(0.0f));
			}
		}
		else
		{
			WidgetTree->RootWidget = CanvasPanel_TreeRoot;
		}
	}

	if (!IsValid(CanvasPanel_LineLayer))
	{
		CanvasPanel_LineLayer = WidgetTree->ConstructWidget<UCanvasPanel>(
			UCanvasPanel::StaticClass(),
			TEXT("CanvasPanel_LineLayer_Runtime")
		);
		CanvasPanel_LineLayer->SetVisibility(ESlateVisibility::HitTestInvisible);

		if (UCanvasPanelSlot* LineLayerSlot = CanvasPanel_TreeRoot->AddChildToCanvas(CanvasPanel_LineLayer))
		{
			LineLayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			LineLayerSlot->SetOffsets(FMargin(0.0f));
			LineLayerSlot->SetAlignment(FVector2D::ZeroVector);
			LineLayerSlot->SetAutoSize(false);
		}
	}

	if (!IsValid(CanvasPanel_NodeLayer))
	{
		CanvasPanel_NodeLayer = WidgetTree->ConstructWidget<UCanvasPanel>(
			UCanvasPanel::StaticClass(),
			TEXT("CanvasPanel_NodeLayer_Runtime")
		);
		CanvasPanel_NodeLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

		if (UCanvasPanelSlot* NodeLayerSlot = CanvasPanel_TreeRoot->AddChildToCanvas(CanvasPanel_NodeLayer))
		{
			NodeLayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			NodeLayerSlot->SetOffsets(FMargin(0.0f));
			NodeLayerSlot->SetAlignment(FVector2D::ZeroVector);
			NodeLayerSlot->SetAutoSize(false);
		}
	}

	if (IsValid(CanvasPanel_LineLayer))
	{
		CanvasPanel_LineLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (IsValid(CanvasPanel_NodeLayer))
	{
		CanvasPanel_NodeLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	NormalizeCanvasFillSlot(CanvasPanel_TreeRoot);
	NormalizeCanvasFillSlot(CanvasPanel_LineLayer);
	NormalizeCanvasFillSlot(CanvasPanel_NodeLayer);

	if (IsValid(CanvasPanel_LineLayer))
	{
		if (UCanvasPanelSlot* LineLayerSlot = Cast<UCanvasPanelSlot>(CanvasPanel_LineLayer->Slot))
		{
			LineLayerSlot->SetZOrder(0);
		}
	}

	if (IsValid(CanvasPanel_NodeLayer))
	{
		if (UCanvasPanelSlot* NodeLayerSlot = Cast<UCanvasPanelSlot>(CanvasPanel_NodeLayer->Slot))
		{
			NodeLayerSlot->SetZOrder(1);
		}
	}
}

void UMetropiaUpgradeTreeWidget::NormalizeCanvasFillSlot(UWidget* Widget) const
{
	if (!IsValid(Widget))
	{
		return;
	}

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CanvasSlot->SetOffsets(FMargin(0.0f));
		CanvasSlot->SetAlignment(FVector2D::ZeroVector);
		CanvasSlot->SetAutoSize(false);
		return;
	}

	if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(Widget->Slot))
	{
		OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
		OverlaySlot->SetVerticalAlignment(VAlign_Fill);
		OverlaySlot->SetPadding(FMargin(0.0f));
	}
}

void UMetropiaUpgradeTreeWidget::ClearVisualLayers()
{
	UpdateHoveredInteractiveNode(NAME_None);

	if (IsValid(CanvasPanel_LineLayer))
	{
		CanvasPanel_LineLayer->ClearChildren();
	}

	if (IsValid(CanvasPanel_NodeLayer))
	{
		CanvasPanel_NodeLayer->ClearChildren();
	}

	InteractiveNodes.Reset();
}

FName UMetropiaUpgradeTreeWidget::FindInteractiveNodeAtLocalPosition(const FVector2D& LocalPosition) const
{
	for (int32 Index = InteractiveNodes.Num() - 1; Index >= 0; --Index)
	{
		const FMetropiaUpgradeTreeInteractiveNode& InteractiveNode = InteractiveNodes[Index];
		if (InteractiveNode.ItemId.IsNone())
		{
			continue;
		}

		const FVector2D Min = InteractiveNode.Position;
		const FVector2D Max = InteractiveNode.Position + InteractiveNode.Size;
		const bool bInside =
			LocalPosition.X >= Min.X &&
			LocalPosition.Y >= Min.Y &&
			LocalPosition.X <= Max.X &&
			LocalPosition.Y <= Max.Y;

		if (bInside)
		{
			return InteractiveNode.ItemId;
		}
	}

	return NAME_None;
}

void UMetropiaUpgradeTreeWidget::UpdateHoveredInteractiveNode(FName NewHoveredItemId)
{
	if (HoveredInteractiveNodeItemId == NewHoveredItemId)
	{
		return;
	}

	const FName PreviousHoveredItemId = HoveredInteractiveNodeItemId;
	HoveredInteractiveNodeItemId = NewHoveredItemId;

	if (!PreviousHoveredItemId.IsNone())
	{
		OnTreeNodeUnhovered.Broadcast(PreviousHoveredItemId);
	}

	if (!HoveredInteractiveNodeItemId.IsNone())
	{
		OnTreeNodeHovered.Broadcast(HoveredInteractiveNodeItemId);
	}
}

const FInv_ItemUpgradeRecipeRow* UMetropiaUpgradeTreeWidget::FindRecipeRow(FName RecipeRowName) const
{
	if (!IsValid(UpgradeRecipeDataTable) || RecipeRowName.IsNone())
	{
		return nullptr;
	}

	return UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(RecipeRowName, TEXT("MetropiaUpgradeTreeWidget::FindRecipeRow"), false);
}

const FInv_ItemUpgradeRecipeRow* UMetropiaUpgradeTreeWidget::FindRecipeByResultItemId(FName ItemId, FName* OutRecipeRowName) const
{
	if (OutRecipeRowName)
	{
		*OutRecipeRowName = NAME_None;
	}

	if (!IsValid(UpgradeRecipeDataTable) || ItemId.IsNone())
	{
		return nullptr;
	}

	for (const FName& RowName : UpgradeRecipeDataTable->GetRowNames())
	{
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(
			RowName,
			TEXT("MetropiaUpgradeTreeWidget::FindRecipeByResultItemId"),
			false
		);

		if (Recipe && Recipe->ResultItemId == ItemId)
		{
			if (OutRecipeRowName)
			{
				*OutRecipeRowName = RowName;
			}

			return Recipe;
		}
	}

	return nullptr;
}

const FInv_ItemCatalogRow* UMetropiaUpgradeTreeWidget::FindItemCatalogRow(FName ItemId) const
{
	if (!IsValid(ItemCatalogDataTable) || ItemId.IsNone())
	{
		return nullptr;
	}

	const FName RowName = ItemId;
	return ItemCatalogDataTable->FindRow<FInv_ItemCatalogRow>(
		RowName,
		TEXT("MetropiaUpgradeTreeWidget::FindItemCatalogRow"),
		false
	);
}

const UInv_ItemComponent* UMetropiaUpgradeTreeWidget::FindDefaultItemComponentByItemId(FName ItemId) const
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
		const FInv_ItemUpgradeRecipeRow* Recipe = UpgradeRecipeDataTable->FindRow<FInv_ItemUpgradeRecipeRow>(
			RowName,
			TEXT("MetropiaUpgradeTreeWidget::FindDefaultItemComponentByItemId"),
			false
		);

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

const UInv_ItemComponent* UMetropiaUpgradeTreeWidget::FindDefaultItemComponentFromActorClass(TSubclassOf<AActor> ActorClass) const
{
	if (!ActorClass)
	{
		return nullptr;
	}

	const AMetropiaItemActor* DefaultItemActor = Cast<AMetropiaItemActor>(ActorClass->GetDefaultObject());
	if (!IsValid(DefaultItemActor))
	{
		return nullptr;
	}

	return DefaultItemActor->GetItemComponent();
}

UWidget* UMetropiaUpgradeTreeWidget::CreateNodeWidget(FName ItemId, int32 Count, bool bHasRecipe, bool bIsRoot)
{
	if (!IsValid(WidgetTree))
	{
		return nullptr;
	}

	const FLinearColor BackgroundColor = bIsRoot
		? FLinearColor(0.28f, 0.19f, 0.36f, 0.92f)
		: bHasRecipe
			? FLinearColor(0.11f, 0.24f, 0.18f, 0.90f)
			: FLinearColor(0.16f, 0.17f, 0.18f, 0.86f);

	UBorder* NodeBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	if (!IsValid(NodeBorder))
	{
		return nullptr;
	}

	NodeBorder->SetBrush(FSlateColorBrush(BackgroundColor));
	NodeBorder->SetPadding(FMargin(5.0f));

	UVerticalBox* ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	NodeBorder->SetContent(ContentBox);

	USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	IconBox->SetWidthOverride(56.0f);
	IconBox->SetHeightOverride(52.0f);

	UImage* IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UTexture2D* IconTexture = GetNodeIcon(ItemId))
	{
		IconImage->SetBrushFromTexture(IconTexture, true);
	}
	else
	{
		IconImage->SetBrush(FSlateColorBrush(FLinearColor(0.35f, 0.35f, 0.35f, 0.85f)));
	}
	IconBox->AddChild(IconImage);

	if (UVerticalBoxSlot* IconSlot = ContentBox->AddChildToVerticalBox(IconBox))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
	}

	UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	NameText->SetText(GetNodeDisplayName(ItemId, Count));
	NameText->SetJustification(ETextJustify::Center);
	NameText->SetAutoWrapText(true);
	NameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));

	FSlateFontInfo NameFont = NameText->GetFont();
	NameFont.Size = 13;
	NameText->SetFont(NameFont);

	if (UVerticalBoxSlot* NameSlot = ContentBox->AddChildToVerticalBox(NameText))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Fill);
		NameSlot->SetPadding(FMargin(1.0f, 0.0f));
	}

	return NodeBorder;
}

FText UMetropiaUpgradeTreeWidget::GetNodeDisplayName(FName ItemId, int32 Count) const
{
	FText DisplayName = FText::FromName(ItemId);

	if (const FInv_ItemCatalogRow* CatalogRow = FindItemCatalogRow(ItemId))
	{
		if (!CatalogRow->DisplayName.IsEmpty())
		{
			DisplayName = CatalogRow->DisplayName;
		}
	}
	else if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		const FInv_ItemManifest Manifest = ItemComponent->GetItemManifest();
		if (const FInv_TextFragment* NameFragment = Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::ItemNameFragment))
		{
			DisplayName = NameFragment->GetText();
		}
	}

	if (Count > 1)
	{
		return FText::Format(
			NSLOCTEXT("MetropiaUpgradeTreeWidget", "NodeCountFormat", "{0} x{1}"),
			DisplayName,
			FText::AsNumber(Count)
		);
	}

	return DisplayName;
}

UTexture2D* UMetropiaUpgradeTreeWidget::GetNodeIcon(FName ItemId) const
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

		if (UTexture2D* IconIdTexture = LoadCatalogIconFromIconId(CatalogRow->IconId))
		{
			return IconIdTexture;
		}

		if (CatalogRow->ItemActorClass)
		{
			if (const UInv_ItemComponent* CatalogItemComponent = FindDefaultItemComponentFromActorClass(CatalogRow->ItemActorClass))
			{
				const FInv_ItemManifest Manifest = CatalogItemComponent->GetItemManifest();
				if (const FInv_ImageFragment* IconFragment = Manifest.GetFragmentOfTypeWithTag<FInv_ImageFragment>(FragmentTags::IconFragment))
				{
					return IconFragment->GetIcon();
				}

				if (const FInv_ImageFragment* AnyIconFragment = Manifest.GetFragmentOfType<FInv_ImageFragment>())
				{
					return AnyIconFragment->GetIcon();
				}
			}
		}
	}

	if (const UInv_ItemComponent* ItemComponent = FindDefaultItemComponentByItemId(ItemId))
	{
		const FInv_ItemManifest Manifest = ItemComponent->GetItemManifest();
		if (const FInv_ImageFragment* IconFragment = Manifest.GetFragmentOfTypeWithTag<FInv_ImageFragment>(FragmentTags::IconFragment))
		{
			return IconFragment->GetIcon();
		}

		if (const FInv_ImageFragment* AnyIconFragment = Manifest.GetFragmentOfType<FInv_ImageFragment>())
		{
			return AnyIconFragment->GetIcon();
		}
	}

	return nullptr;
}

void UMetropiaUpgradeTreeWidget::AddLine(const FVector2D& Position, const FVector2D& Size)
{
	if (!IsValid(CanvasPanel_LineLayer) || !IsValid(WidgetTree) || Size.X <= 0.0f || Size.Y <= 0.0f)
	{
		return;
	}

	UImage* LineImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (!IsValid(LineImage))
	{
		return;
	}

	LineImage->SetBrush(FSlateColorBrush(LineColor));

	if (UCanvasPanelSlot* CanvasSlot = CanvasPanel_LineLayer->AddChildToCanvas(LineImage))
	{
		CanvasSlot->SetAlignment(FVector2D::ZeroVector);
		CanvasSlot->SetAutoSize(false);
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
	}
}

void UMetropiaUpgradeTreeWidget::AddOrthogonalConnection(const FVector2D& ParentCenterBottom, const TArray<FVector2D>& ChildCenterTopList)
{
	if (ChildCenterTopList.Num() == 0)
	{
		return;
	}

	const float HalfThickness = LineThickness * 0.5f;

	if (ChildCenterTopList.Num() == 1)
	{
		const FVector2D& ChildTop = ChildCenterTopList[0];
		AddLine(
			FVector2D(ParentCenterBottom.X - HalfThickness, ParentCenterBottom.Y),
			FVector2D(LineThickness, ChildTop.Y - ParentCenterBottom.Y)
		);
		return;
	}

	const float MiddleY = (ParentCenterBottom.Y + ChildCenterTopList[0].Y) * 0.5f;

	AddLine(
		FVector2D(ParentCenterBottom.X - HalfThickness, ParentCenterBottom.Y),
		FVector2D(LineThickness, MiddleY - ParentCenterBottom.Y)
	);

	float MinChildX = ChildCenterTopList[0].X;
	float MaxChildX = ChildCenterTopList[0].X;

	for (const FVector2D& ChildTop : ChildCenterTopList)
	{
		MinChildX = FMath::Min(MinChildX, ChildTop.X);
		MaxChildX = FMath::Max(MaxChildX, ChildTop.X);
	}

	AddLine(
		FVector2D(MinChildX, MiddleY - HalfThickness),
		FVector2D(MaxChildX - MinChildX, LineThickness)
	);

	for (const FVector2D& ChildTop : ChildCenterTopList)
	{
		AddLine(
			FVector2D(ChildTop.X - HalfThickness, MiddleY),
			FVector2D(LineThickness, ChildTop.Y - MiddleY)
		);
	}
}
