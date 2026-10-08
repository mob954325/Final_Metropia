#include "SMetropiaSoundManagerWidget.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DesktopPlatformModule.h"
#include "FileHelpers.h"
#include "IDesktopPlatform.h"
#include "MetropiaSoundDataAsset.h"
#include "MetropiaSoundManifestImporter.h"
#include "MetropiaSoundSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "PropertyCustomizationHelpers.h"
#include "ScopedTransaction.h"
#include "Sound/SoundBase.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

#define LOCTEXT_NAMESPACE "SMetropiaSoundManagerWidget"

namespace MetropiaSoundManagerColumns
{
	const FName SoundId(TEXT("SoundId"));
	const FName Category(TEXT("Category"));
	const FName Sound(TEXT("Sound"));
	const FName Volume(TEXT("Volume"));
	const FName Pitch(TEXT("Pitch"));
	const FName Status(TEXT("Status"));
	const FName Actions(TEXT("Actions"));
}

void SMetropiaSoundManagerWidget::Construct(const FArguments& InArgs)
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
				.Text(this, &SMetropiaSoundManagerWidget::GetActiveAssetText)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 4.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &SMetropiaSoundManagerWidget::GetSummaryText)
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
				SNew(SSearchBox)
				.HintText(LOCTEXT("SearchHint", "Search SoundId or Sound asset"))
				.OnTextChanged(this, &SMetropiaSoundManagerWidget::OnSearchTextChanged)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("ReloadButton", "Reload"))
				.OnClicked(this, &SMetropiaSoundManagerWidget::OnReloadClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("AddEntryButton", "Add Entry"))
				.IsEnabled(this, &SMetropiaSoundManagerWidget::HasLoadedDataAsset)
				.OnClicked(this, &SMetropiaSoundManagerWidget::OnAddEntryClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			.VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(this, &SMetropiaSoundManagerWidget::GetAutoLinkCheckState)
				.OnCheckStateChanged(this, &SMetropiaSoundManagerWidget::OnAutoLinkCheckStateChanged)
				.ToolTipText(LOCTEXT("AutoLinkTooltip", "켜면 SoundId와 이름이 같은 사운드 에셋을 자동으로 연결합니다. 기본은 꺼짐이며, 끄면 Sound 칸이 비어 있어 직접 골라 넣습니다."))
				[
					SNew(STextBlock)
					.Text(LOCTEXT("AutoLinkCheckBox", "Auto-link sound assets"))
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("BulkImportButton", "Import CSV/JSON"))
				.IsEnabled(this, &SMetropiaSoundManagerWidget::HasLoadedDataAsset)
				.OnClicked(this, &SMetropiaSoundManagerWidget::OnBulkImportClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("SaveButton", "Save"))
				.IsEnabled(this, &SMetropiaSoundManagerWidget::HasLoadedDataAsset)
				.OnClicked(this, &SMetropiaSoundManagerWidget::OnSaveClicked)
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SNew(SUniformGridPanel)
			.SlotPadding(FMargin(2.0f))
			+ SUniformGridPanel::Slot(0, 0)
			[
				BuildCategoryButton(TOptional<EMetropiaSoundCategory>(), LOCTEXT("AllCategory", "All"))
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				BuildCategoryButton(EMetropiaSoundCategory::BGM, LOCTEXT("BGMCategory", "BGM"))
			]
			+ SUniformGridPanel::Slot(2, 0)
			[
				BuildCategoryButton(EMetropiaSoundCategory::AMB, LOCTEXT("AMBCategory", "AMB"))
			]
			+ SUniformGridPanel::Slot(3, 0)
			[
				BuildCategoryButton(EMetropiaSoundCategory::SFX, LOCTEXT("SFXCategory", "SFX"))
			]
			+ SUniformGridPanel::Slot(4, 0)
			[
				BuildCategoryButton(EMetropiaSoundCategory::UI, LOCTEXT("UICategory", "UI"))
			]
			+ SUniformGridPanel::Slot(5, 0)
			[
				BuildCategoryButton(EMetropiaSoundCategory::System, LOCTEXT("SystemCategory", "System"))
			]
		]

		// 카테고리 버튼 바로 아래에 같은 열 배치로 채널 수 입력칸을 둔다.
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SNew(SUniformGridPanel)
			.SlotPadding(FMargin(2.0f))
			+ SUniformGridPanel::Slot(0, 0)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ChannelsLabel", "Channels"))
				.ToolTipText(LOCTEXT("ChannelsTooltip", "카테고리별 동시에 재생할 수 있는 소리 수입니다. 가득 차면 가장 오래된 소리를 끊고 새 소리를 재생합니다. 게임(PIE)을 다시 시작하면 반영됩니다."))
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				BuildChannelEntry(EMetropiaSoundCategory::BGM)
			]
			+ SUniformGridPanel::Slot(2, 0)
			[
				BuildChannelEntry(EMetropiaSoundCategory::AMB)
			]
			+ SUniformGridPanel::Slot(3, 0)
			[
				BuildChannelEntry(EMetropiaSoundCategory::SFX)
			]
			+ SUniformGridPanel::Slot(4, 0)
			[
				BuildChannelEntry(EMetropiaSoundCategory::UI)
			]
			+ SUniformGridPanel::Slot(5, 0)
			[
				BuildChannelEntry(EMetropiaSoundCategory::System)
			]
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SAssignNew(EntryListView, SListView<TSharedPtr<FMetropiaSoundEntryEditorItem>>)
			.ListItemsSource(&FilteredEntries)
			.OnGenerateRow(this, &SMetropiaSoundManagerWidget::GenerateEntryRow)
			.HeaderRow
			(
				SNew(SHeaderRow)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::SoundId)
				.DefaultLabel(LOCTEXT("SoundIdColumn", "SoundId"))
				.FillWidth(0.18f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Category)
				.DefaultLabel(LOCTEXT("CategoryColumn", "Type"))
				.FixedWidth(70.0f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Sound)
				.DefaultLabel(LOCTEXT("SoundColumn", "Sound"))
				.FillWidth(0.32f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Volume)
				.DefaultLabel(LOCTEXT("VolumeColumn", "Volume"))
				.FixedWidth(90.0f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Pitch)
				.DefaultLabel(LOCTEXT("PitchColumn", "Pitch"))
				.FixedWidth(90.0f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Status)
				.DefaultLabel(LOCTEXT("StatusColumn", "Status"))
				.FillWidth(0.18f)
				+ SHeaderRow::Column(MetropiaSoundManagerColumns::Actions)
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

FMetropiaSoundEntry* SMetropiaSoundManagerWidget::GetEntry(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item) const
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !Item.IsValid() || !DataAsset->SoundEntries.IsValidIndex(Item->EntryIndex))
	{
		return nullptr;
	}

	return &DataAsset->SoundEntries[Item->EntryIndex];
}

FText SMetropiaSoundManagerWidget::GetCategoryText(EMetropiaSoundCategory Category) const
{
	switch (Category)
	{
	case EMetropiaSoundCategory::BGM:
		return LOCTEXT("CategoryBGM", "BGM");
	case EMetropiaSoundCategory::SFX:
		return LOCTEXT("CategorySFX", "SFX");
	case EMetropiaSoundCategory::UI:
		return LOCTEXT("CategoryUI", "UI");
	case EMetropiaSoundCategory::AMB:
		return LOCTEXT("CategoryAMB", "AMB");
	case EMetropiaSoundCategory::System:
		return LOCTEXT("CategorySystem", "System");
	default:
		return LOCTEXT("CategoryUnknown", "Unknown");
	}
}

FText SMetropiaSoundManagerWidget::GetEntryStatusText(int32 EntryIndex) const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !DataAsset->SoundEntries.IsValidIndex(EntryIndex))
	{
		return LOCTEXT("InvalidStatus", "Invalid");
	}

	const FMetropiaSoundEntry& Entry = DataAsset->SoundEntries[EntryIndex];
	if (Entry.SoundId.IsNone())
	{
		return LOCTEXT("MissingIdStatus", "Missing Id");
	}

	if (!IsValid(Entry.Sound))
	{
		return LOCTEXT("MissingSoundStatus", "Missing Sound");
	}

	if (IsSoundIdDuplicate(EntryIndex))
	{
		return LOCTEXT("DuplicateIdStatus", "Duplicate Id");
	}

	return LOCTEXT("OkStatus", "OK");
}

FSlateColor SMetropiaSoundManagerWidget::GetEntryStatusColor(int32 EntryIndex) const
{
	const FText StatusText = GetEntryStatusText(EntryIndex);
	if (StatusText.EqualTo(LOCTEXT("OkStatus", "OK")))
	{
		return FSlateColor(FLinearColor(0.25f, 0.75f, 0.35f));
	}

	return FSlateColor(FLinearColor(0.95f, 0.55f, 0.20f));
}

void SMetropiaSoundManagerWidget::SetEntrySoundId(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, FName SoundId)
{
	FMetropiaSoundEntry* Entry = GetEntry(Item);
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->SoundId == SoundId)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetSoundIdTransaction", "Set Metropia Sound Id"));
	DataAsset->Modify();
	Entry->SoundId = SoundId;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::SetEntryCategory(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, EMetropiaSoundCategory Category)
{
	FMetropiaSoundEntry* Entry = GetEntry(Item);
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->Category == Category)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetCategoryTransaction", "Set Metropia Sound Category"));
	DataAsset->Modify();
	Entry->Category = Category;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::SetEntrySound(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, USoundBase* Sound)
{
	FMetropiaSoundEntry* Entry = GetEntry(Item);
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset) || Entry->Sound == Sound)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetSoundTransaction", "Set Metropia Sound Asset"));
	DataAsset->Modify();
	Entry->Sound = Sound;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::SetEntryVolume(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, float VolumeMultiplier)
{
	FMetropiaSoundEntry* Entry = GetEntry(Item);
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset))
	{
		return;
	}

	const float ClampedVolume = FMath::Max(0.0f, VolumeMultiplier);
	if (FMath::IsNearlyEqual(Entry->VolumeMultiplier, ClampedVolume))
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetVolumeTransaction", "Set Metropia Sound Volume"));
	DataAsset->Modify();
	Entry->VolumeMultiplier = ClampedVolume;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::SetEntryPitch(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item, float PitchMultiplier)
{
	FMetropiaSoundEntry* Entry = GetEntry(Item);
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!Entry || !IsValid(DataAsset))
	{
		return;
	}

	const float ClampedPitch = FMath::Max(0.0f, PitchMultiplier);
	if (FMath::IsNearlyEqual(Entry->PitchMultiplier, ClampedPitch))
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetPitchTransaction", "Set Metropia Sound Pitch"));
	DataAsset->Modify();
	Entry->PitchMultiplier = ClampedPitch;
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::DeleteEntry(const TSharedPtr<FMetropiaSoundEntryEditorItem>& Item)
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !Item.IsValid() || !DataAsset->SoundEntries.IsValidIndex(Item->EntryIndex))
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("DeleteEntryTransaction", "Delete Metropia Sound Entry"));
	DataAsset->Modify();
	DataAsset->SoundEntries.RemoveAt(Item->EntryIndex);
	DataAsset->MarkPackageDirty();
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::SetChannelCount(EMetropiaSoundCategory Category, int32 ChannelCount)
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return;
	}

	const int32 ClampedCount = FMath::Clamp(ChannelCount, UMetropiaSoundDataAsset::MinChannelCount, UMetropiaSoundDataAsset::MaxChannelCount);
	if (DataAsset->GetChannelCount(Category) == ClampedCount)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("SetChannelCountTransaction", "Set Metropia Sound Channel Count"));
	DataAsset->Modify();
	DataAsset->SetChannelCount(Category, ClampedCount);
	DataAsset->MarkPackageDirty();
}

TSharedRef<SWidget> SMetropiaSoundManagerWidget::BuildChannelEntry(EMetropiaSoundCategory Category)
{
	return SNew(SNumericEntryBox<int32>)
		.MinValue(UMetropiaSoundDataAsset::MinChannelCount)
		.MaxValue(UMetropiaSoundDataAsset::MaxChannelCount)
		.IsEnabled(this, &SMetropiaSoundManagerWidget::HasLoadedDataAsset)
		.Value(this, &SMetropiaSoundManagerWidget::GetChannelValue, Category)
		.OnValueCommitted(this, &SMetropiaSoundManagerWidget::OnChannelCommitted, Category);
}

TOptional<int32> SMetropiaSoundManagerWidget::GetChannelValue(EMetropiaSoundCategory Category) const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return TOptional<int32>();
	}

	return DataAsset->GetChannelCount(Category);
}

void SMetropiaSoundManagerWidget::OnChannelCommitted(int32 NewValue, ETextCommit::Type CommitType, EMetropiaSoundCategory Category)
{
	SetChannelCount(Category, NewValue);
}

TSharedRef<ITableRow> SMetropiaSoundManagerWidget::GenerateEntryRow(
	TSharedPtr<FMetropiaSoundEntryEditorItem> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SMetropiaSoundEntryRow, OwnerTable)
		.Item(Item)
		.OwnerWidget(SharedThis(this));
}

TSharedRef<SWidget> SMetropiaSoundManagerWidget::BuildCategoryButton(TOptional<EMetropiaSoundCategory> Category, FText Label)
{
	return SNew(SButton)
		.Text(Label)
		.ButtonColorAndOpacity(this, &SMetropiaSoundManagerWidget::GetCategoryButtonColor, Category)
		.OnClicked(this, &SMetropiaSoundManagerWidget::OnCategoryClicked, Category);
}

FReply SMetropiaSoundManagerWidget::OnCategoryClicked(TOptional<EMetropiaSoundCategory> Category)
{
	ActiveCategory = Category;
	RebuildEntryList();
	return FReply::Handled();
}

FReply SMetropiaSoundManagerWidget::OnReloadClicked()
{
	ReloadDataAsset();
	return FReply::Handled();
}

FReply SMetropiaSoundManagerWidget::OnAddEntryClicked()
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return FReply::Handled();
	}

	const FScopedTransaction Transaction(LOCTEXT("AddEntryTransaction", "Add Metropia Sound Entry"));
	DataAsset->Modify();

	FMetropiaSoundEntry NewEntry;
	NewEntry.SoundId = MakeUniqueSoundId();
	NewEntry.Category = GetAddCategory();
	DataAsset->SoundEntries.Add(NewEntry);
	DataAsset->MarkPackageDirty();

	RebuildEntryList();
	return FReply::Handled();
}

ECheckBoxState SMetropiaSoundManagerWidget::GetAutoLinkCheckState() const
{
	return bAutoLinkSoundAssets ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SMetropiaSoundManagerWidget::OnAutoLinkCheckStateChanged(ECheckBoxState NewState)
{
	bAutoLinkSoundAssets = (NewState == ECheckBoxState::Checked);
}

USoundBase* SMetropiaSoundManagerWidget::FindSoundAssetForSoundId(FName SoundId) const
{
	const FString ExpectedName = FMetropiaSoundManifestImporter::ResolveExpectedAssetName(SoundId);

	const FAssetRegistryModule& AssetRegistryModule =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	FARFilter Filter;
	Filter.ClassPaths.Add(USoundBase::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;

	TArray<FAssetData> Assets;
	AssetRegistryModule.Get().GetAssets(Filter, Assets);

	USoundBase* Match = nullptr;
	for (const FAssetData& Asset : Assets)
	{
		if (Asset.AssetName.ToString() != ExpectedName)
		{
			continue;
		}

		// 같은 이름의 후보가 둘 이상이면 모호하므로 연결하지 않는다.
		if (Match != nullptr)
		{
			return nullptr;
		}

		Match = Cast<USoundBase>(Asset.GetAsset());
	}

	return Match;
}

void SMetropiaSoundManagerWidget::ApplyManifestEntries(const TArray<FMetropiaSoundEntry>& ParsedEntries)
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return;
	}

	TSet<FName> ExistingIds;
	for (const FMetropiaSoundEntry& Existing : DataAsset->SoundEntries)
	{
		ExistingIds.Add(Existing.SoundId);
	}

	TArray<FMetropiaSoundEntry> ToAdd;
	int32 SkippedCount = 0;
	int32 AutoLinkedCount = 0;
	int32 AutoLinkMissCount = 0;

	for (const FMetropiaSoundEntry& Parsed : ParsedEntries)
	{
		if (ExistingIds.Contains(Parsed.SoundId))
		{
			// 이미 손으로 맞춰둔 볼륨·에셋 연결을 덮어쓰지 않는다.
			++SkippedCount;
			continue;
		}

		FMetropiaSoundEntry NewEntry = Parsed;
		if (bAutoLinkSoundAssets)
		{
			if (USoundBase* Found = FindSoundAssetForSoundId(NewEntry.SoundId))
			{
				NewEntry.Sound = Found;
				++AutoLinkedCount;
			}
			else
			{
				++AutoLinkMissCount;
			}
		}

		ExistingIds.Add(NewEntry.SoundId);
		ToAdd.Add(NewEntry);
	}

	if (ToAdd.Num() == 0)
	{
		return;
	}

	const FText Summary = FText::FromString(FString::Printf(
		TEXT("새로 추가: %d행\n기존 SoundId와 겹쳐 건너뜀: %d행\n자동 연결됨: %d행\n짝을 못 찾음: %d행\n\n적용할까요?"),
		ToAdd.Num(), SkippedCount, AutoLinkedCount, AutoLinkMissCount));

	if (FMessageDialog::Open(EAppMsgType::YesNo, Summary) != EAppReturnType::Yes)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("BulkImportTransaction", "Import Metropia Sound Manifest"));
	DataAsset->Modify();
	DataAsset->SoundEntries.Append(ToAdd);
	DataAsset->MarkPackageDirty();

	RebuildEntryList();
}

FReply SMetropiaSoundManagerWidget::OnBulkImportClicked()
{
	if (!HasLoadedDataAsset())
	{
		return FReply::Handled();
	}

	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (DesktopPlatform == nullptr)
	{
		return FReply::Handled();
	}

	TArray<FString> SelectedFiles;
	const bool bPicked = DesktopPlatform->OpenFileDialog(
		FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
		TEXT("사운드 매니페스트 선택"),
		FPaths::ProjectDir(),
		TEXT(""),
		TEXT("Sound manifest (*.csv;*.json)|*.csv;*.json"),
		EFileDialogFlags::None,
		SelectedFiles);

	if (!bPicked || SelectedFiles.Num() == 0)
	{
		return FReply::Handled();
	}

	const FString FilePath = SelectedFiles[0];

	FString FileText;
	if (!FFileHelper::LoadFileToString(FileText, *FilePath))
	{
		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString(FString::Printf(TEXT("파일을 읽지 못했습니다:\n%s"), *FilePath)));
		return FReply::Handled();
	}

	const EMetropiaSoundManifestFormat Format = FPaths::GetExtension(FilePath).Equals(TEXT("json"), ESearchCase::IgnoreCase)
		? EMetropiaSoundManifestFormat::JSON
		: EMetropiaSoundManifestFormat::CSV;

	const FMetropiaSoundManifestParseResult ParseResult =
		FMetropiaSoundManifestImporter::ParseManifest(FileText, Format);

	if (ParseResult.Errors.Num() > 0)
	{
		const FString ErrorText = FString::Join(ParseResult.Errors, TEXT("\n"));
		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString(FString::Printf(TEXT("오류 %d건:\n%s"), ParseResult.Errors.Num(), *ErrorText)));
	}

	if (ParseResult.Entries.Num() == 0)
	{
		return FReply::Handled();
	}

	ApplyManifestEntries(ParseResult.Entries);
	return FReply::Handled();
}

FReply SMetropiaSoundManagerWidget::OnSaveClicked()
{
	UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return FReply::Handled();
	}

	TArray<UPackage*> PackagesToSave;
	PackagesToSave.Add(DataAsset->GetOutermost());
	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, false, false);
	return FReply::Handled();
}

void SMetropiaSoundManagerWidget::OnSearchTextChanged(const FText& InSearchText)
{
	SearchText = InSearchText;
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::ReloadDataAsset()
{
	const UMetropiaSoundSettings* Settings = GetDefault<UMetropiaSoundSettings>();
	ActiveDataAsset = IsValid(Settings) ? Settings->DefaultSoundDataAsset.LoadSynchronous() : nullptr;
	RebuildEntryList();
}

void SMetropiaSoundManagerWidget::RebuildEntryList()
{
	FilteredEntries.Empty();

	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (IsValid(DataAsset))
	{
		for (int32 EntryIndex = 0; EntryIndex < DataAsset->SoundEntries.Num(); ++EntryIndex)
		{
			const FMetropiaSoundEntry& Entry = DataAsset->SoundEntries[EntryIndex];
			if (DoesEntryMatchFilter(Entry))
			{
				FilteredEntries.Add(MakeShared<FMetropiaSoundEntryEditorItem>(EntryIndex));
			}
		}

		FilteredEntries.Sort([DataAsset](const TSharedPtr<FMetropiaSoundEntryEditorItem>& Left, const TSharedPtr<FMetropiaSoundEntryEditorItem>& Right)
		{
			if (!Left.IsValid() || !Right.IsValid())
			{
				return false;
			}

			const FMetropiaSoundEntry& LeftEntry = DataAsset->SoundEntries[Left->EntryIndex];
			const FMetropiaSoundEntry& RightEntry = DataAsset->SoundEntries[Right->EntryIndex];
			if (LeftEntry.Category != RightEntry.Category)
			{
				return static_cast<uint8>(LeftEntry.Category) < static_cast<uint8>(RightEntry.Category);
			}

			return LeftEntry.SoundId.LexicalLess(RightEntry.SoundId);
		});
	}

	if (EntryListView.IsValid())
	{
		EntryListView->RequestListRefresh();
	}
}

bool SMetropiaSoundManagerWidget::DoesEntryMatchFilter(const FMetropiaSoundEntry& Entry) const
{
	if (ActiveCategory.IsSet() && Entry.Category != ActiveCategory.GetValue())
	{
		return false;
	}

	const FString SearchString = SearchText.ToString().TrimStartAndEnd();
	if (SearchString.IsEmpty())
	{
		return true;
	}

	const FString SoundIdString = Entry.SoundId.ToString();
	const FString SoundName = IsValid(Entry.Sound) ? Entry.Sound->GetName() : FString();
	return SoundIdString.Contains(SearchString, ESearchCase::IgnoreCase)
		|| SoundName.Contains(SearchString, ESearchCase::IgnoreCase);
}

bool SMetropiaSoundManagerWidget::HasLoadedDataAsset() const
{
	return IsValid(ActiveDataAsset.Get());
}

bool SMetropiaSoundManagerWidget::IsSoundIdDuplicate(int32 EntryIndex) const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset) || !DataAsset->SoundEntries.IsValidIndex(EntryIndex))
	{
		return false;
	}

	const FName SoundId = DataAsset->SoundEntries[EntryIndex].SoundId;
	if (SoundId.IsNone())
	{
		return false;
	}

	int32 MatchingCount = 0;
	for (const FMetropiaSoundEntry& Entry : DataAsset->SoundEntries)
	{
		if (Entry.SoundId == SoundId)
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

FName SMetropiaSoundManagerWidget::MakeUniqueSoundId() const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return TEXT("NewSound");
	}

	const FString BaseName(TEXT("NewSound"));
	FString Candidate = BaseName;
	int32 Suffix = 1;

	while (true)
	{
		const FName CandidateName(*Candidate);
		const bool bExists = DataAsset->SoundEntries.ContainsByPredicate([CandidateName](const FMetropiaSoundEntry& Entry)
		{
			return Entry.SoundId == CandidateName;
		});

		if (!bExists)
		{
			return CandidateName;
		}

		Candidate = FString::Printf(TEXT("%s_%03d"), *BaseName, Suffix++);
	}
}

FText SMetropiaSoundManagerWidget::GetActiveAssetText() const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return LOCTEXT("NoDataAsset", "DefaultSoundDataAsset is not set in Metropia Sound Settings.");
	}

	return FText::Format(
		LOCTEXT("ActiveAssetFormat", "Editing: {0}"),
		FText::FromString(DataAsset->GetPathName())
	);
}

FText SMetropiaSoundManagerWidget::GetSummaryText() const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return LOCTEXT("EmptySummary", "Set a sound data asset in Project Settings, then press Reload.");
	}

	return FText::Format(
		LOCTEXT("SummaryFormat", "{0} entries | BGM {1} | AMB {2} | SFX {3} | UI {4} | System {5}"),
		FText::AsNumber(DataAsset->SoundEntries.Num()),
		FText::AsNumber(CountEntries(EMetropiaSoundCategory::BGM)),
		FText::AsNumber(CountEntries(EMetropiaSoundCategory::AMB)),
		FText::AsNumber(CountEntries(EMetropiaSoundCategory::SFX)),
		FText::AsNumber(CountEntries(EMetropiaSoundCategory::UI)),
		FText::AsNumber(CountEntries(EMetropiaSoundCategory::System))
	);
}

FSlateColor SMetropiaSoundManagerWidget::GetCategoryButtonColor(TOptional<EMetropiaSoundCategory> Category) const
{
	const bool bBothUnset = !ActiveCategory.IsSet() && !Category.IsSet();
	const bool bSameCategory = ActiveCategory.IsSet() && Category.IsSet() && ActiveCategory.GetValue() == Category.GetValue();
	if (bBothUnset || bSameCategory)
	{
		return FSlateColor(FLinearColor(0.16f, 0.32f, 0.52f));
	}

	return FSlateColor(FLinearColor(0.08f, 0.08f, 0.08f));
}

int32 SMetropiaSoundManagerWidget::CountEntries(TOptional<EMetropiaSoundCategory> Category) const
{
	const UMetropiaSoundDataAsset* DataAsset = ActiveDataAsset.Get();
	if (!IsValid(DataAsset))
	{
		return 0;
	}

	if (!Category.IsSet())
	{
		return DataAsset->SoundEntries.Num();
	}

	int32 Count = 0;
	for (const FMetropiaSoundEntry& Entry : DataAsset->SoundEntries)
	{
		if (Entry.Category == Category.GetValue())
		{
			++Count;
		}
	}

	return Count;
}

EMetropiaSoundCategory SMetropiaSoundManagerWidget::GetAddCategory() const
{
	return ActiveCategory.IsSet() ? ActiveCategory.GetValue() : EMetropiaSoundCategory::SFX;
}

void SMetropiaSoundEntryRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTableView)
{
	Item = InArgs._Item;
	OwnerWidget = InArgs._OwnerWidget;
	CategoryOptions.Add(MakeShared<EMetropiaSoundCategory>(EMetropiaSoundCategory::BGM));
	CategoryOptions.Add(MakeShared<EMetropiaSoundCategory>(EMetropiaSoundCategory::AMB));
	CategoryOptions.Add(MakeShared<EMetropiaSoundCategory>(EMetropiaSoundCategory::SFX));
	CategoryOptions.Add(MakeShared<EMetropiaSoundCategory>(EMetropiaSoundCategory::UI));
	CategoryOptions.Add(MakeShared<EMetropiaSoundCategory>(EMetropiaSoundCategory::System));

	SMultiColumnTableRow<TSharedPtr<FMetropiaSoundEntryEditorItem>>::Construct(
		FSuperRowType::FArguments().Padding(FMargin(2.0f)),
		OwnerTableView
	);
}

TSharedRef<SWidget> SMetropiaSoundEntryRow::GenerateWidgetForColumn(const FName& ColumnName)
{
	if (ColumnName == MetropiaSoundManagerColumns::SoundId)
	{
		return SNew(SEditableTextBox)
			.Text(this, &SMetropiaSoundEntryRow::GetSoundIdText)
			.OnTextCommitted(this, &SMetropiaSoundEntryRow::OnSoundIdCommitted);
	}

	if (ColumnName == MetropiaSoundManagerColumns::Category)
	{
		return SNew(SComboBox<TSharedPtr<EMetropiaSoundCategory>>)
			.OptionsSource(&CategoryOptions)
			.InitiallySelectedItem(GetSelectedCategoryItem())
			.OnGenerateWidget(this, &SMetropiaSoundEntryRow::GenerateCategoryOption)
			.OnSelectionChanged(this, &SMetropiaSoundEntryRow::OnCategorySelectionChanged)
			[
				SNew(STextBlock)
				.Text(this, &SMetropiaSoundEntryRow::GetCategoryText)
			];
	}

	if (ColumnName == MetropiaSoundManagerColumns::Sound)
	{
		return SNew(SObjectPropertyEntryBox)
			.AllowedClass(USoundBase::StaticClass())
			.AllowClear(true)
			.ObjectPath(this, &SMetropiaSoundEntryRow::GetSoundObjectPath)
			.OnObjectChanged(this, &SMetropiaSoundEntryRow::OnSoundChanged);
	}

	if (ColumnName == MetropiaSoundManagerColumns::Volume)
	{
		return SNew(SNumericEntryBox<float>)
			.MinValue(0.0f)
			.MinSliderValue(0.0f)
			.Value(this, &SMetropiaSoundEntryRow::GetVolumeValue)
			.OnValueCommitted(this, &SMetropiaSoundEntryRow::OnVolumeCommitted);
	}

	if (ColumnName == MetropiaSoundManagerColumns::Pitch)
	{
		return SNew(SNumericEntryBox<float>)
			.MinValue(0.0f)
			.MinSliderValue(0.0f)
			.Value(this, &SMetropiaSoundEntryRow::GetPitchValue)
			.OnValueCommitted(this, &SMetropiaSoundEntryRow::OnPitchCommitted);
	}

	if (ColumnName == MetropiaSoundManagerColumns::Status)
	{
		return SNew(STextBlock)
			.Text(this, &SMetropiaSoundEntryRow::GetStatusText)
			.ColorAndOpacity(this, &SMetropiaSoundEntryRow::GetStatusColor);
	}

	if (ColumnName == MetropiaSoundManagerColumns::Actions)
	{
		return SNew(SButton)
			.Text(LOCTEXT("DeleteButton", "Delete"))
			.OnClicked(this, &SMetropiaSoundEntryRow::OnDeleteClicked);
	}

	return SNew(STextBlock)
		.Text(FText::GetEmpty());
}

FMetropiaSoundEntry* SMetropiaSoundEntryRow::GetEntry() const
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	return Owner.IsValid() ? Owner->GetEntry(Item) : nullptr;
}

FText SMetropiaSoundEntryRow::GetSoundIdText() const
{
	if (const FMetropiaSoundEntry* Entry = GetEntry())
	{
		return FText::FromName(Entry->SoundId);
	}

	return FText::GetEmpty();
}

FText SMetropiaSoundEntryRow::GetCategoryText() const
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	const FMetropiaSoundEntry* Entry = GetEntry();
	if (!Owner.IsValid() || !Entry)
	{
		return FText::GetEmpty();
	}

	return Owner->GetCategoryText(Entry->Category);
}

TSharedPtr<EMetropiaSoundCategory> SMetropiaSoundEntryRow::GetSelectedCategoryItem() const
{
	const FMetropiaSoundEntry* Entry = GetEntry();
	if (!Entry)
	{
		return nullptr;
	}

	for (const TSharedPtr<EMetropiaSoundCategory>& Category : CategoryOptions)
	{
		if (Category.IsValid() && *Category == Entry->Category)
		{
			return Category;
		}
	}

	return nullptr;
}

TSharedRef<SWidget> SMetropiaSoundEntryRow::GenerateCategoryOption(TSharedPtr<EMetropiaSoundCategory> Category)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid() || !Category.IsValid())
	{
		return SNew(STextBlock)
			.Text(FText::GetEmpty());
	}

	return SNew(STextBlock)
		.Text(Owner->GetCategoryText(*Category));
}

FString SMetropiaSoundEntryRow::GetSoundObjectPath() const
{
	if (const FMetropiaSoundEntry* Entry = GetEntry())
	{
		return IsValid(Entry->Sound) ? Entry->Sound->GetPathName() : FString();
	}

	return FString();
}

TOptional<float> SMetropiaSoundEntryRow::GetVolumeValue() const
{
	if (const FMetropiaSoundEntry* Entry = GetEntry())
	{
		return Entry->VolumeMultiplier;
	}

	return TOptional<float>();
}

TOptional<float> SMetropiaSoundEntryRow::GetPitchValue() const
{
	if (const FMetropiaSoundEntry* Entry = GetEntry())
	{
		return Entry->PitchMultiplier;
	}

	return TOptional<float>();
}

FText SMetropiaSoundEntryRow::GetStatusText() const
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid() || !Item.IsValid())
	{
		return FText::GetEmpty();
	}

	return Owner->GetEntryStatusText(Item->EntryIndex);
}

FSlateColor SMetropiaSoundEntryRow::GetStatusColor() const
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid() || !Item.IsValid())
	{
		return FSlateColor::UseForeground();
	}

	return Owner->GetEntryStatusColor(Item->EntryIndex);
}

void SMetropiaSoundEntryRow::OnSoundIdCommitted(const FText& NewText, ETextCommit::Type CommitType)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid())
	{
		return;
	}

	const FString NewSoundIdString = NewText.ToString().TrimStartAndEnd();
	Owner->SetEntrySoundId(Item, NewSoundIdString.IsEmpty() ? NAME_None : FName(*NewSoundIdString));
}

void SMetropiaSoundEntryRow::OnCategorySelectionChanged(TSharedPtr<EMetropiaSoundCategory> Category, ESelectInfo::Type SelectInfo)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid() && Category.IsValid())
	{
		Owner->SetEntryCategory(Item, *Category);
	}
}

void SMetropiaSoundEntryRow::OnSoundChanged(const FAssetData& AssetData)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (!Owner.IsValid())
	{
		return;
	}

	Owner->SetEntrySound(Item, Cast<USoundBase>(AssetData.GetAsset()));
}

void SMetropiaSoundEntryRow::OnVolumeCommitted(float NewValue, ETextCommit::Type CommitType)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryVolume(Item, NewValue);
	}
}

void SMetropiaSoundEntryRow::OnPitchCommitted(float NewValue, ETextCommit::Type CommitType)
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->SetEntryPitch(Item, NewValue);
	}
}

FReply SMetropiaSoundEntryRow::OnDeleteClicked()
{
	const TSharedPtr<SMetropiaSoundManagerWidget> Owner = OwnerWidget.Pin();
	if (Owner.IsValid())
	{
		Owner->DeleteEntry(Item);
	}

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

#endif
