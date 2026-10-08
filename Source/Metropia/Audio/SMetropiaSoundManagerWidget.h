#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "MetropiaSoundTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"

class STableViewBase;
class UMetropiaSoundDataAsset;
class USoundBase;
struct FAssetData;

struct FMetropiaSoundEntryEditorItem
{
	explicit FMetropiaSoundEntryEditorItem(int32 InEntryIndex)
		: EntryIndex(InEntryIndex)
	{
	}

	int32 EntryIndex = INDEX_NONE;
};

/**
 * @brief SoundManager 설정 탭
 * @author 이성호
 */
class SMetropiaSoundManagerWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMetropiaSoundManagerWidget)
	{
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FMetropiaSoundEntry* GetEntry(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item) const;
	FText GetCategoryText(EMetropiaSoundCategory Category) const;
	FText GetEntryStatusText(int32 EntryIndex) const;
	FSlateColor GetEntryStatusColor(int32 EntryIndex) const;
	void SetEntrySoundId(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, FName SoundId);
	void SetEntryCategory(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, EMetropiaSoundCategory Category);
	void SetEntrySound(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, USoundBase* Sound);
	void SetEntryVolume(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, float VolumeMultiplier);
	void SetEntryPitch(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, float PitchMultiplier);
	void DeleteEntry(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item);
	void SetChannelCount(EMetropiaSoundCategory Category, int32 ChannelCount);

private:
	TSharedRef<SWidget> BuildChannelEntry(EMetropiaSoundCategory Category);
	TOptional<int32> GetChannelValue(EMetropiaSoundCategory Category) const;
	void OnChannelCommitted(int32 NewValue, ETextCommit::Type CommitType, EMetropiaSoundCategory Category);
	FReply OnBulkImportClicked();
	void ApplyManifestEntries(const TArray<FMetropiaSoundEntry>& ParsedEntries);
	USoundBase* FindSoundAssetForSoundId(FName SoundId) const;
	ECheckBoxState GetAutoLinkCheckState() const;
	void OnAutoLinkCheckStateChanged(ECheckBoxState NewState);
	TSharedRef<ITableRow> GenerateEntryRow(TSharedPtr<FMetropiaSoundEntryEditorItem> Item, const TSharedRef<STableViewBase>& OwnerTable);
	TSharedRef<SWidget> BuildCategoryButton(TOptional<EMetropiaSoundCategory> Category, FText Label);
	FReply OnCategoryClicked(TOptional<EMetropiaSoundCategory> Category);
	FReply OnReloadClicked();
	FReply OnAddEntryClicked();
	FReply OnSaveClicked();
	void OnSearchTextChanged(const FText& InSearchText);
	void ReloadDataAsset();
	void RebuildEntryList();
	bool DoesEntryMatchFilter(const FMetropiaSoundEntry& Entry) const;
	bool HasLoadedDataAsset() const;
	bool IsSoundIdDuplicate(int32 EntryIndex) const;
	FName MakeUniqueSoundId() const;
	FText GetActiveAssetText() const;
	FText GetSummaryText() const;
	FSlateColor GetCategoryButtonColor(TOptional<EMetropiaSoundCategory> Category) const;
	int32 CountEntries(TOptional<EMetropiaSoundCategory> Category) const;
	EMetropiaSoundCategory GetAddCategory() const;

private:
	TWeakObjectPtr<UMetropiaSoundDataAsset> ActiveDataAsset;
	TArray<TSharedPtr<FMetropiaSoundEntryEditorItem>> FilteredEntries;
	TSharedPtr<SListView<TSharedPtr<FMetropiaSoundEntryEditorItem>>> EntryListView;
	TOptional<EMetropiaSoundCategory> ActiveCategory;
	FText SearchText;
	bool bAutoLinkSoundAssets = false;
};

class SMetropiaSoundEntryRow : public SMultiColumnTableRow<TSharedPtr<FMetropiaSoundEntryEditorItem>>
{
public:
	SLATE_BEGIN_ARGS(SMetropiaSoundEntryRow)
	{
	}
		SLATE_ARGUMENT(TSharedPtr<FMetropiaSoundEntryEditorItem>, Item)
		SLATE_ARGUMENT(TWeakPtr<SMetropiaSoundManagerWidget>, OwnerWidget)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTableView);
	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override;

private:
	FMetropiaSoundEntry* GetEntry() const;
	FText GetSoundIdText() const;
	FText GetCategoryText() const;
	TSharedPtr<EMetropiaSoundCategory> GetSelectedCategoryItem() const;
	TSharedRef<SWidget> GenerateCategoryOption(TSharedPtr<EMetropiaSoundCategory> Category);
	FString GetSoundObjectPath() const;
	TOptional<float> GetVolumeValue() const;
	TOptional<float> GetPitchValue() const;
	FText GetStatusText() const;
	FSlateColor GetStatusColor() const;
	void OnSoundIdCommitted(const FText& NewText, ETextCommit::Type CommitType);
	void OnCategorySelectionChanged(TSharedPtr<EMetropiaSoundCategory> Category, ESelectInfo::Type SelectInfo);
	void OnSoundChanged(const FAssetData& AssetData);
	void OnVolumeCommitted(float NewValue, ETextCommit::Type CommitType);
	void OnPitchCommitted(float NewValue, ETextCommit::Type CommitType);
	FReply OnDeleteClicked();

private:
	TSharedPtr<FMetropiaSoundEntryEditorItem> Item;
	TWeakPtr<SMetropiaSoundManagerWidget> OwnerWidget;
	TArray<TSharedPtr<EMetropiaSoundCategory>> CategoryOptions;
};

#endif
