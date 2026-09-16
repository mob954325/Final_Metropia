#include "SMetropiaNiagaraManagerWidget.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetData.h"
#include "FileHelpers.h"
#include "MetropiaNiagaraDataAsset.h"
#include "MetropiaNiagaraSettings.h"
#include "NiagaraSystem.h"
#include "PropertyCustomizationHelpers.h"
#include "ScopedTransaction.h"
#include "SGameplayTagCombo.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

#define LOCTEXT_NAMESPACE "SMetropiaNiagaraManagerWidget"

namespace MetropiaNiagaraManagerColumns
{
	const FName NiagaraTag(TEXT("NiagaraTag"));
	const FName NiagaraSystem(TEXT("NiagaraSystem"));
	const FName Scale(TEXT("Scale"));
	const FName AutoDestroy(TEXT("AutoDestroy"));
	const FName AutoActivate(TEXT("AutoActivate"));
	const FName Status(TEXT("Status"));
	const FName Actions(TEXT("Actions"));
}

void SMetropiaNiagaraManagerWidget::Construct(const FArguments& InArgs)
{
	ReloadDataAsset();

	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(this, &SMetropiaNiagaraManagerWidget::GetActiveAssetText)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 4.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &SMetropiaNiagaraManagerWidget::GetSummaryText)
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNew(SSpacer)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("ReloadButton", "Reload"))
				.OnClicked(this, &SMetropiaNiagaraManagerWidget::OnReloadClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("AddEntryButton", "Add Entry"))
				.IsEnabled(this, &SMetropiaNiagaraManagerWidget::HasLoadedDataAsset)
				.OnClicked(this, &SMetropiaNiagaraManagerWidget::OnAddEntryClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("SaveButton", "Save"))
				.IsEnabled(this, &SMetropiaNiagaraManagerWidget::HasLoadedDataAsset)
				.OnClicked(this, &SMetropiaNiagaraManagerWidget::OnSaveClicked)
			]
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SAssignNew(EntryListView, SListView<TSharedPtr<FMetropiaNiagaraEntryEditorItem>>)
			.ListItemsSource(&FilteredEntries)
			.OnGenerateRow(this, &SMetropiaNiagaraManagerWidget::GenerateEntryRow)
			.HeaderRow
			(
				SNew(SHeaderRow)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::NiagaraTag)
				.DefaultLabel(LOCTEXT("NiagaraTagColumn", "NiagaraTag"))
				.FillWidth(0.26f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::NiagaraSystem)
				.DefaultLabel(LOCTEXT("NiagaraSystemColumn", "NiagaraSystem"))
				.FillWidth(0.30f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::Scale)
				.DefaultLabel(LOCTEXT("ScaleColumn", "Scale"))
				.FillWidth(0.22f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::AutoDestroy)
				.DefaultLabel(LOCTEXT("AutoDestroyColumn", "AutoDestroy"))
				.FixedWidth(85.0f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::AutoActivate)
				.DefaultLabel(LOCTEXT("AutoActivateColumn", "AutoActivate"))
				.FixedWidth(85.0f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::Status)
				.DefaultLabel(LOCTEXT("StatusColumn", "Status"))
				.FillWidth(0.16f)
				+ SHeaderRow::Column(MetropiaNiagaraManagerColumns::Actions)
				.DefaultLabel(FText::GetEmpty())
				.FixedWidth(70.0f)
			)
		]
	];

	if (EntryListView.IsValid())
	{
		EntryListView->RequestListRefresh();
	}
}

FMetropiaNiagaraEntry* SMetropiaNiagaraManagerWidget::GetEntry(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item) const
{
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !Item.IsValid() || !DataAsset->NiagaraEntries.IsValidIndex(Item->EntryIndex))
	{
		return nullptr;
	}

	return &DataAsset->NiagaraEntries[Item->EntryIndex];
}

FText SMetropiaNiagaraManagerWidget::GetEntryStatusText(int32 EntryIndex) const
{
	const UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !DataAsset->NiagaraEntries.IsValidIndex(EntryIndex))
	{
		return LOCTEXT("InvalidStatus", "Invalid");
	}

	const FMetropiaNiagaraEntry& Entry = DataAsset->NiagaraEntries[EntryIndex];
	if (!Entry.NiagaraTag.IsValid())
	{
		return LOCTEXT("MissingTagStatus", "Missing Tag");
	}

	if (!IsValid(Entry.NiagaraSystem))
	{
		return LOCTEXT("MissingNiagaraStatus", "Missing Niagara");
	}

	if (IsNiagaraTagDuplicate(EntryIndex))
	{
		return LOCTEXT("DuplicateTagStatus", "Duplicate Tag");
	}

	return LOCTEXT("OkStatus", "OK");
}

FSlateColor SMetropiaNiagaraManagerWidget::GetEntryStatusColor(int32 EntryIndex) const
{
	const FText StatusText = GetEntryStatusText(EntryIndex);
	if (StatusText.EqualTo(LOCTEXT("OkStatus", "OK")))
	{
		return FSlateColor(FLinearColor(0.25f, 0.75f, 0.35f));
	}

	return FSlateColor(FLinearColor(0.95f, 0.55f, 0.20f));
}

void SMetropiaNiagaraManagerWidget::SetEntryNiagaraTag(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, FGameplayTag NiagaraTag)
{
	FMetropiaNiagaraEntry* Entry = GetEntry(Item);
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->NiagaraTag == NiagaraTag)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetNiagaraTagTransaction", "Set Metropia Niagara Tag"));
	DataAsset->Modify();
	Entry->NiagaraTag = NiagaraTag;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::SetEntryNiagaraSystem(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, UNiagaraSystem* NiagaraSystem)
{
	FMetropiaNiagaraEntry* Entry = GetEntry(Item);
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->NiagaraSystem == NiagaraSystem)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetNiagaraSystemTransaction", "Set Metropia Niagara System"));
	DataAsset->Modify();
	Entry->NiagaraSystem = NiagaraSystem;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::SetEntryScaleComponent(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, int32 AxisIndex, float Value)
{
	FMetropiaNiagaraEntry* Entry = GetEntry(Item);
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || AxisIndex < 0 || AxisIndex > 2)
	{
		return;
	}

	if (FMath::IsNearlyEqual(static_cast<float>(Entry->Scale[AxisIndex]), Value))
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetScaleTransaction", "Set Metropia Niagara Scale"));
	DataAsset->Modify();
	Entry->Scale[AxisIndex] = Value;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::SetEntryAutoDestroy(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, bool bAutoDestroy)
{
	FMetropiaNiagaraEntry* Entry = GetEntry(Item);
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->bAutoDestroy == bAutoDestroy)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetAutoDestroyTransaction", "Set Metropia Niagara AutoDestroy"));
	DataAsset->Modify();
	Entry->bAutoDestroy = bAutoDestroy;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::SetEntryAutoActivate(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item, bool bAutoActivate)
{
	FMetropiaNiagaraEntry* Entry = GetEntry(Item);
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->bAutoActivate == bAutoActivate)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetAutoActivateTransaction", "Set Metropia Niagara AutoActivate"));
	DataAsset->Modify();
	Entry->bAutoActivate = bAutoActivate;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::DeleteEntry(const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Item)
{
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !Item.IsValid() || !DataAsset->NiagaraEntries.IsValidIndex(Item->EntryIndex))
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("DeleteEntryTransaction", "Delete Metropia Niagara Entry"));
	DataAsset->Modify();
	DataAsset->NiagaraEntries.RemoveAt(Item->EntryIndex);
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

TSharedRef<ITableRow> SMetropiaNiagaraManagerWidget::GenerateEntryRow(
	TSharedPtr<FMetropiaNiagaraEntryEditorItem> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SMetropiaNiagaraEntryRow, OwnerTable)
		.Item(Item)
		.OwnerWidget(SharedThis(this));
}

FReply SMetropiaNiagaraManagerWidget::OnReloadClicked()
{
	ReloadDataAsset();
	return FReply::Handled();
}

FReply SMetropiaNiagaraManagerWidget::OnAddEntryClicked()
{
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return FReply::Handled();
	}

	const FScopedTransaction Transaction(LOCTEXT("AddEntryTransaction", "Add Metropia Niagara Entry"));
	DataAsset->Modify();

	FMetropiaNiagaraEntry NewEntry;
	DataAsset->NiagaraEntries.Add(NewEntry);
	DataAsset->MarkPackageDirty();

	RebuildEntryList();
	return FReply::Handled();
}

FReply SMetropiaNiagaraManagerWidget::OnSaveClicked()
{
	UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return FReply::Handled();
	}

	TArray<UPackage*> PackagesToSave;
	PackagesToSave.Add(DataAsset->GetOutermost());
	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, false, false);
	return FReply::Handled();
}

void SMetropiaNiagaraManagerWidget::ReloadDataAsset()
{
	const UMetropiaNiagaraSettings* Settings = GetDefault<UMetropiaNiagaraSettings>();
	ActiveDataAsset = IsValid(Settings) ? Settings->DefaultNiagaraDataAsset.LoadSynchronous() : nullptr;
	RebuildEntryList();
}

void SMetropiaNiagaraManagerWidget::RebuildEntryList()
{
	FilteredEntries.Empty();

	const UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (IsValid(DataAsset))
	{
		for (int32 EntryIndex = 0; EntryIndex < DataAsset->NiagaraEntries.Num(); ++EntryIndex)
		{
			FilteredEntries.Add(MakeShared<FMetropiaNiagaraEntryEditorItem>(EntryIndex));
		}

		FilteredEntries.Sort([DataAsset](const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Left, const TSharedPtr<FMetropiaNiagaraEntryEditorItem>& Right)
		{
			if (!Left.IsValid() || !Right.IsValid())
			{
				return false;
			}

			const FMetropiaNiagaraEntry& LeftEntry = DataAsset->NiagaraEntries[Left->EntryIndex];
			const FMetropiaNiagaraEntry& RightEntry = DataAsset->NiagaraEntries[Right->EntryIndex];
			return LeftEntry.NiagaraTag.ToString() < RightEntry.NiagaraTag.ToString();
		});
	}

	if (EntryListView.IsValid())
	{
		EntryListView->RequestListRefresh();
	}
}

bool SMetropiaNiagaraManagerWidget::HasLoadedDataAsset() const
{
	return IsValid(ActiveDataAsset.Get());
}

bool SMetropiaNiagaraManagerWidget::IsNiagaraTagDuplicate(int32 EntryIndex) const
{
	const UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !DataAsset->NiagaraEntries.IsValidIndex(EntryIndex))
	{
		return false;
	}

	const FGameplayTag NiagaraTag = DataAsset->NiagaraEntries[EntryIndex].NiagaraTag;
	if (!NiagaraTag.IsValid())
	{
		return false;
	}

	int32 MatchingCount = 0;
	for (const FMetropiaNiagaraEntry& Entry : DataAsset->NiagaraEntries)
	{
		if (Entry.NiagaraTag == NiagaraTag)
		{
			++MatchingCount;
			if (MatchingCount > 1)
			{
				return true;
			}
		}
	}

	return false;
}

FText SMetropiaNiagaraManagerWidget::GetActiveAssetText() const
{
	const UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return LOCTEXT("NoDataAsset", "DefaultNiagaraDataAsset is not set in Metropia Niagara Settings.");
	}

	return FText::Format(
		LOCTEXT("ActiveAssetFormat", "Editing: {0}"),
		FText::FromString(DataAsset->GetPathName())
	);
}

FText SMetropiaNiagaraManagerWidget::GetSummaryText() const
{
	const UMetropiaNiagaraDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return LOCTEXT("EmptySummary", "Set a niagara data asset in Project Settings, then press Reload.");
	}

	return FText::Format(
		LOCTEXT("SummaryFormat", "{0} entries"),
		FText::AsNumber(DataAsset->NiagaraEntries.Num())
	);
}

void SMetropiaNiagaraEntryRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTableView)
{
	Item = InArgs._Item;
	OwnerWidget = InArgs._OwnerWidget;

	SMultiColumnTableRow<TSharedPtr<FMetropiaNiagaraEntryEditorItem>>::Construct(
		FSuperRowType::FArguments().Padding(FMargin(2.0f)),
		OwnerTableView
	);
}

TSharedRef<SWidget> SMetropiaNiagaraEntryRow::GenerateWidgetForColumn(const FName& ColumnName)
{
	if (ColumnName == MetropiaNiagaraManagerColumns::NiagaraTag)
	{
		return SNew(SGameplayTagCombo)
			.Filter(TEXT("Niagara"))
			.Tag(this, &SMetropiaNiagaraEntryRow::GetNiagaraTag)
			.OnTagChanged(this, &SMetropiaNiagaraEntryRow::OnNiagaraTagChanged);
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::NiagaraSystem)
	{
		return SNew(SObjectPropertyEntryBox)
			.AllowedClass(UNiagaraSystem::StaticClass())
			.AllowClear(true)
			.ObjectPath(this, &SMetropiaNiagaraEntryRow::GetNiagaraSystemObjectPath)
			.OnObjectChanged(this, &SMetropiaNiagaraEntryRow::OnNiagaraSystemChanged);
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::Scale)
	{
		return SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.0f, 0.0f, 2.0f, 0.0f)
			[
				BuildScaleEntryBox(0)
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.0f, 0.0f, 2.0f, 0.0f)
			[
				BuildScaleEntryBox(1)
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				BuildScaleEntryBox(2)
			];
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::AutoDestroy)
	{
		return SNew(SCheckBox)
			.IsChecked(this, &SMetropiaNiagaraEntryRow::GetAutoDestroyState)
			.OnCheckStateChanged(this, &SMetropiaNiagaraEntryRow::OnAutoDestroyChanged);
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::AutoActivate)
	{
		return SNew(SCheckBox)
			.IsChecked(this, &SMetropiaNiagaraEntryRow::GetAutoActivateState)
			.OnCheckStateChanged(this, &SMetropiaNiagaraEntryRow::OnAutoActivateChanged);
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::Status)
	{
		return SNew(STextBlock)
			.Text(this, &SMetropiaNiagaraEntryRow::GetStatusText)
			.ColorAndOpacity(this, &SMetropiaNiagaraEntryRow::GetStatusColor);
	}

	if (ColumnName == MetropiaNiagaraManagerColumns::Actions)
	{
		return SNew(SButton)
			.Text(LOCTEXT("DeleteButton", "Delete"))
			.OnClicked(this, &SMetropiaNiagaraEntryRow::OnDeleteClicked);
	}

	return SNew(STextBlock)
		.Text(FText::GetEmpty());
}

FMetropiaNiagaraEntry* SMetropiaNiagaraEntryRow::GetEntry() const
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	return Owner.IsValid() ? Owner->GetEntry(Item) : nullptr;
}

FGameplayTag SMetropiaNiagaraEntryRow::GetNiagaraTag() const
{
	if (const FMetropiaNiagaraEntry* Entry = GetEntry())
	{
		return Entry->NiagaraTag;
	}

	return FGameplayTag();
}

FString SMetropiaNiagaraEntryRow::GetNiagaraSystemObjectPath() const
{
	if (const FMetropiaNiagaraEntry* Entry = GetEntry())
	{
		return IsValid(Entry->NiagaraSystem) ? Entry->NiagaraSystem->GetPathName() : FString();
	}

	return FString();
}

TOptional<float> SMetropiaNiagaraEntryRow::GetScaleValue(int32 AxisIndex) const
{
	const FMetropiaNiagaraEntry* Entry = GetEntry();
	if (Entry && AxisIndex >= 0 && AxisIndex <= 2)
	{
		return static_cast<float>(Entry->Scale[AxisIndex]);
	}

	return TOptional<float>();
}

ECheckBoxState SMetropiaNiagaraEntryRow::GetAutoDestroyState() const
{
	if (const FMetropiaNiagaraEntry* Entry = GetEntry())
	{
		return Entry->bAutoDestroy ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
	}

	return ECheckBoxState::Undetermined;
}

ECheckBoxState SMetropiaNiagaraEntryRow::GetAutoActivateState() const
{
	if (const FMetropiaNiagaraEntry* Entry = GetEntry())
	{
		return Entry->bAutoActivate ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
	}

	return ECheckBoxState::Undetermined;
}

FText SMetropiaNiagaraEntryRow::GetStatusText() const
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid() || !Item.IsValid())
	{
		return FText::GetEmpty();
	}

	return Owner->GetEntryStatusText(Item->EntryIndex);
}

FSlateColor SMetropiaNiagaraEntryRow::GetStatusColor() const
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid() || !Item.IsValid())
	{
		return FSlateColor::UseForeground();
	}

	return Owner->GetEntryStatusColor(Item->EntryIndex);
}

TSharedRef<SWidget> SMetropiaNiagaraEntryRow::BuildScaleEntryBox(int32 AxisIndex)
{
	return SNew(SNumericEntryBox<float>)
		.MinValue(0.0f)
		.MinSliderValue(0.0f)
		.Value(this, &SMetropiaNiagaraEntryRow::GetScaleValue, AxisIndex)
		.OnValueCommitted(this, &SMetropiaNiagaraEntryRow::OnScaleCommitted, AxisIndex);
}

void SMetropiaNiagaraEntryRow::OnNiagaraTagChanged(const FGameplayTag NewTag)
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryNiagaraTag(Item, NewTag);
	}
}

void SMetropiaNiagaraEntryRow::OnNiagaraSystemChanged(const FAssetData& AssetData)
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid())
	{
		return;
	}

	Owner->SetEntryNiagaraSystem(Item, Cast<UNiagaraSystem>(AssetData.GetAsset()));
}

void SMetropiaNiagaraEntryRow::OnScaleCommitted(float NewValue, ETextCommit::Type CommitType, int32 AxisIndex)
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryScaleComponent(Item, AxisIndex, FMath::Max(0.0f, NewValue));
	}
}

void SMetropiaNiagaraEntryRow::OnAutoDestroyChanged(ECheckBoxState NewState)
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryAutoDestroy(Item, NewState == ECheckBoxState::Checked);
	}
}

void SMetropiaNiagaraEntryRow::OnAutoActivateChanged(ECheckBoxState NewState)
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryAutoActivate(Item, NewState == ECheckBoxState::Checked);
	}
}

FReply SMetropiaNiagaraEntryRow::OnDeleteClicked()
{
	const TSharedPtr<SMetropiaNiagaraManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->DeleteEntry(Item);
	}

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

#endif
