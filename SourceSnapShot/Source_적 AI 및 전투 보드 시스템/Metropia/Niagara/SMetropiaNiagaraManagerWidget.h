#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MetropiaNiagaraTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"

class STableViewBase;
class UMetropiaNiagaraDataAsset;
class UNiagaraSystem;
struct FAssetData;

struct FMetropiaNiagaraEntryEditorItem
{
	explicit FMetropiaNiagaraEntryEditorItem(int32 InEntryIndex)
		: EntryIndex(InEntryIndex)
	{
	}

	int32 EntryIndex = INDEX_NONE;
};

class SMetropiaNiagaraManagerWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMetropiaNiagaraManagerWidget)
	{
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FMetropiaNiagaraEntry* GetEntry(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item) const;
	FText GetEntryStatusText(int32 EntryIndex) const;
	FSlateColor GetEntryStatusColor(int32 EntryIndex) const;
	void SetEntryNiagaraTag(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, FGameplayTag NiagaraTag);
	void SetEntryNiagaraSystem(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, UNiagaraSystem* NiagaraSystem);
	void SetEntryScaleComponent(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, int32 AxisIndex, float Value);
	void SetEntryAutoDestroy(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, bool bAutoDestroy);
	void SetEntryAutoActivate(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, bool bAutoActivate);
	void DeleteEntry(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item);

private:
	TSharedRef<ITableRow> GenerateEntryRow(TSharedPtr<FMetropiaNiagaraEntryEditorItem> Item, const TSharedRef<STableViewBase>& OwnerTable);
	FReply OnReloadClicked();
	FReply OnAddEntryClicked();
	FReply OnSaveClicked();
	void ReloadDataAsset();
	void RebuildEntryList();
	bool HasLoadedDataAsset() const;
	bool IsNiagaraTagDuplicate(int32 EntryIndex) const;
	FText GetActiveAssetText() const;
	FText GetSummaryText() const;

private:
	TWeakObjectPtr<UMetropiaNiagaraDataAsset> ActiveDataAsset;
	TArray<TSharedPtr<FMetropiaNiagaraEntryEditorItem>> FilteredEntries;
	TSharedPtr<SListView<TSharedPtr<FMetropiaNiagaraEntryEditorItem>>> EntryListView;
};

class SMetropiaNiagaraEntryRow : public SMultiColumnTableRow<TSharedPtr<FMetropiaNiagaraEntryEditorItem>>
{
public:
	SLATE_BEGIN_ARGS(SMetropiaNiagaraEntryRow)
	{
	}
		SLATE_ARGUMENT(TSharedPtr<FMetropiaNiagaraEntryEditorItem>, Item)
		SLATE_ARGUMENT(TWeakPtr<SMetropiaNiagaraManagerWidget>, OwnerWidget)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTableView);
	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override;

private:
	FMetropiaNiagaraEntry* GetEntry() const;
	FGameplayTag GetNiagaraTag() const;
	FString GetNiagaraSystemObjectPath() const;
	TOptional<float> GetScaleValue(int32 AxisIndex) const;
	ECheckBoxState GetAutoDestroyState() const;
	ECheckBoxState GetAutoActivateState() const;
	FText GetStatusText() const;
	FSlateColor GetStatusColor() const;
	TSharedRef<SWidget> BuildScaleEntryBox(int32 AxisIndex);
	void OnNiagaraTagChanged(const FGameplayTag NewTag);
	void OnNiagaraSystemChanged(const FAssetData& AssetData);
	void OnScaleCommitted(float NewValue, ETextCommit::Type CommitType, int32 AxisIndex);
	void OnAutoDestroyChanged(ECheckBoxState NewState);
	void OnAutoActivateChanged(ECheckBoxState NewState);
	FReply OnDeleteClicked();

private:
	TSharedPtr<FMetropiaNiagaraEntryEditorItem> Item;
	TWeakPtr<SMetropiaNiagaraManagerWidget> OwnerWidget;
};

#endif
