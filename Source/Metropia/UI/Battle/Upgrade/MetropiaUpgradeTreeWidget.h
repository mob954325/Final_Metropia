#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaUpgradeTreeWidget.generated.h"

class UCanvasPanel;
class AActor;
class UCommonTreeView;
class UDataTable;
class UImage;
class UInv_ItemComponent;
class UTexture2D;
class UWidget;
struct FInv_ItemCatalogRow;
struct FInv_ItemUpgradeRecipeRow;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaUpgradeTreeNodeClicked, FName, ItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaUpgradeTreeNodeHovered, FName, ItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetropiaUpgradeTreeNodeUnhovered, FName, ItemId);

struct FMetropiaUpgradeTreeVisualNode
{
	FName ItemId = NAME_None;
	FName RecipeRowName = NAME_None;
	int32 Count = 1;
	int32 Depth = 0;
	int32 LeafCount = 1;
	bool bHasRecipe = false;
	FVector2D Position = FVector2D::ZeroVector;
	TArray<TSharedPtr<FMetropiaUpgradeTreeVisualNode>> Children;
};

struct FMetropiaUpgradeTreeInteractiveNode
{
	FName ItemId = NAME_None;
	FVector2D Position = FVector2D::ZeroVector;
	FVector2D Size = FVector2D::ZeroVector;
};

/**
 * @brief		업그레이드 조합식을 트리 형태로 보여주는 위젯
 * @authors		이창진, 강성근
 */
UCLASS()
class METROPIA_API UMetropiaUpgradeTreeWidget : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void SetUpgradeRecipeData(UDataTable* InUpgradeRecipeDataTable);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void SetItemCatalogData(UDataTable* InItemCatalogDataTable);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void ShowSingleItem(FName ItemId);

	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void ShowRecipe(FName RecipeRowName);
	
	UFUNCTION(BlueprintCallable, Category = "Metropia|Upgrade")
	void ClearTree();

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeTreeNodeClicked OnTreeNodeClicked;

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeTreeNodeHovered OnTreeNodeHovered;

	UPROPERTY(BlueprintAssignable, Category = "Metropia|Upgrade")
	FOnMetropiaUpgradeTreeNodeUnhovered OnTreeNodeUnhovered;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	
private:
	void EnsureCanvasLayers();
	void NormalizeCanvasFillSlot(UWidget* Widget) const;
	void ClearVisualLayers();

	const FInv_ItemUpgradeRecipeRow* FindRecipeRow(FName RecipeRowName) const;
	const FInv_ItemUpgradeRecipeRow* FindRecipeByResultItemId(FName ItemId, FName* OutRecipeRowName = nullptr) const;
	const FInv_ItemCatalogRow* FindItemCatalogRow(FName ItemId) const;
	const UInv_ItemComponent* FindDefaultItemComponentByItemId(FName ItemId) const;
	const UInv_ItemComponent* FindDefaultItemComponentFromActorClass(TSubclassOf<AActor> ActorClass) const;

	UWidget* CreateNodeWidget(FName ItemId, int32 Count, bool bHasRecipe, bool bIsRoot);
	FText GetNodeDisplayName(FName ItemId, int32 Count) const;
	UTexture2D* GetNodeIcon(FName ItemId) const;

	void AddLine(const FVector2D& Position, const FVector2D& Size);
	void AddOrthogonalConnection(const FVector2D& ParentCenterBottom, const TArray<FVector2D>& ChildCenterTopList);
	FName FindInteractiveNodeAtLocalPosition(const FVector2D& LocalPosition) const;
	void UpdateHoveredInteractiveNode(FName NewHoveredItemId);
	static void AddOrMergeChildItem(TArray<TPair<FName, int32>>& ChildItems, FName ItemId, int32 Count);
	static UTexture2D* LoadCatalogIconFromDirectory(FName IconId, const FString& DirectoryPath);
	static UTexture2D* LoadCatalogIconFromIconId(FName IconId);

private:
	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	TObjectPtr<UDataTable> UpgradeRecipeDataTable;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

protected:
	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	FVector2D NodeSize = FVector2D(104.0f, 92.0f);

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	FVector2D ParentLineAnchorOffset = FVector2D(52.0f, 70.0f);

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	FVector2D ChildLineAnchorOffset = FVector2D(52.0f, 4.0f);

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float HorizontalGap = 48.0f;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float LevelSpacing = 126.0f;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float TreePadding = 16.0f;

	// 트리가 너무 아래로 내려가면 이 수치를 낮추세요 
	// 트리가 너무 위로 붙으면 이 수치를 올리세요
	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float TopReservedHeight = 38.0f;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float DesiredTreeWidth = 620.0f;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	float LineThickness = 4.0f;

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	FLinearColor LineColor = FLinearColor(0.70f, 0.86f, 1.0f, 0.85f);

	UPROPERTY(EditAnywhere, Category = "Metropia|Upgrade|Tree")
	int32 MaxTreeDepth = 4;

private:
	TArray<FMetropiaUpgradeTreeInteractiveNode> InteractiveNodes;
	FName HoveredInteractiveNodeItemId = NAME_None;

	//UPROPERTY(meta=(BindWidgetOptional))
	//TObjectPtr<UCommonTreeView> CommonTreeView_ItemTreeView;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel_TreeRoot;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel_LineLayer;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel_NodeLayer;
};
