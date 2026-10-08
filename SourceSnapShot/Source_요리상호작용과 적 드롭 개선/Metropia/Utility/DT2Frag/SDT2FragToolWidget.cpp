/*
* [260805] DT2Fragment 툴 위젯 신규 작성
*/

/**
 * @date	2026-08-05
 */

#include "SDT2FragToolWidget.h"

#if WITH_EDITOR

#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "DT2FragApplier.h"
#include "DT2FragCsvParser.h"
#include "DT2FragLog.h"
#include "DT2FragMappingAsset.h"
#include "DT2FragPlanner.h"
#include "DT2FragToolParams.h"
#include "DT2FragValidator.h"
#include "Engine/DataTable.h"
#include "HAL/FileManager.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SDT2FragToolWidget"

void SDT2FragToolWidget::Construct(const FArguments& InArgs)
{
	Params = NewObject<UDT2FragToolParams>();
	Params->AddToRoot();
	Params->LoadConfig();

	FPropertyEditorModule& PropertyEditor =
		FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	FDetailsViewArgs Args;
	Args.bAllowSearch = false;
	Args.bHideSelectionTip = true;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;

	DetailsView = PropertyEditor.CreateDetailView(Args);
	DetailsView->SetObject(Params);

	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			DetailsView.ToSharedRef()
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			SNew(SButton)
			.Text(LOCTEXT("Load", "Load (분석만 · 파일을 쓰지 않음)"))
			.OnClicked(this, &SDT2FragToolWidget::OnLoadClicked)
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			SNew(SButton)
			.Text(LOCTEXT("Apply", "적용 (파일을 수정한다)"))
			.IsEnabled(this, &SDT2FragToolWidget::IsApplyEnabled)
			.OnClicked(this, &SDT2FragToolWidget::OnApplyClicked)
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("StaleWarning", "입력이 변경됨 — 다시 Load 필요"))
			.ColorAndOpacity(FLinearColor(1.f, 0.6f, 0.2f))
			.Visibility_Lambda([this]()
			{
				const_cast<SDT2FragToolWidget*>(this)->UpdateStaleState();
				return bStale ? EVisibility::Visible : EVisibility::Collapsed;
			})
		]

		+ SVerticalBox::Slot().FillHeight(1.f).Padding(4.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ResultBox, SVerticalBox)
			]
		]
	];
}

SDT2FragToolWidget::~SDT2FragToolWidget()
{
	if (Params)
	{
		Params->RemoveFromRoot();
	}
}

FReply SDT2FragToolWidget::OnLoadClicked()
{
	Params->SaveConfig();

	CurrentPlan = FDT2FragPlan();
	SheetSummary.Reset();

	// 0. 생성 폴더 검증. 신규 아이템이 있는데 폴더가 없으면 BP 생성은 실패해도 Row 는 남는다.
	if (Params->CreateFolder.Path.IsEmpty())
	{
		FDT2FragReport Gate;
		Gate.Add(EDT2FragGrade::Failed, NAME_None, TEXT("CreateFolder"),
			TEXT("에셋 생성 폴더가 지정되지 않았다. 신규 아이템이 있으면 BP 를 만들 수 없다."));
		Gate.bAborted = true;
		CurrentPlan.Report = Gate;
		CurrentPlan.bBlocked = true;
		bHasPlan = false;
		RebuildResultPanel();
		return FReply::Handled();
	}

	// 1. 매핑 검증 (CSV 없이)
	FDT2FragReport Gate;
	FDT2FragValidator::ValidateMapping(Params->Mapping.LoadSynchronous(),
		Params->Catalog.LoadSynchronous(), Gate);
	if (Gate.bAborted)
	{
		CurrentPlan.Report = Gate;
		CurrentPlan.bBlocked = true;
		bHasPlan = false;
		RebuildResultPanel();
		return FReply::Handled();
	}

	// 2. CSV 파싱
	FDT2FragSheet Sheet;
	FString Error;
	if (!FDT2FragCsvParser::ParseFile(Params->SheetCsvPath.FilePath, Sheet, Error))
	{
		Gate.Add(EDT2FragGrade::Failed, NAME_None, TEXT("CSV"), Error);
		Gate.bAborted = true;
		CurrentPlan.Report = Gate;
		CurrentPlan.bBlocked = true;
		bHasPlan = false;
		RebuildResultPanel();
		return FReply::Handled();
	}

	SheetSummary = FString::Printf(TEXT("시트 %d행 / 헤더 %d개 인식"),
		Sheet.Rows.Num(), Sheet.Headers.Num());

	// 3. 헤더 지문
	FDT2FragValidator::ValidateSheet(Params->Mapping.LoadSynchronous(), Sheet, Gate);
	if (Gate.bAborted)
	{
		CurrentPlan.Report = Gate;
		CurrentPlan.bBlocked = true;
		bHasPlan = false;
		RebuildResultPanel();
		return FReply::Handled();
	}

	// 4. 분석
	CurrentPlan = FDT2FragPlanner::Analyze(Params, Sheet);
	CurrentPlan.Report.Entries.Append(Gate.Entries);

	LoadedSheetPath = Params->SheetCsvPath.FilePath;
	LoadedSheetTimestamp = IFileManager::Get().GetTimeStamp(*LoadedSheetPath);
	LoadedCatalogPath = Params->Catalog.ToSoftObjectPath();
	LoadedMappingPath = Params->Mapping.ToSoftObjectPath();
	bHasPlan = !CurrentPlan.bBlocked;
	bStale = false;

	RebuildResultPanel();
	return FReply::Handled();
}

FText SDT2FragToolWidget::GradeToText(EDT2FragGrade Grade)
{
	switch (Grade)
	{
	case EDT2FragGrade::Success:       return LOCTEXT("GradeSuccess", "성공");
	case EDT2FragGrade::FragmentAdded: return LOCTEXT("GradeAdded", "Fragment 추가");
	case EDT2FragGrade::Created:       return LOCTEXT("GradeCreated", "생성");
	case EDT2FragGrade::Failed:        return LOCTEXT("GradeFailed", "실패");
	case EDT2FragGrade::Warning:       return LOCTEXT("GradeWarning", "주의");
	case EDT2FragGrade::LinkMissing:   return LOCTEXT("GradeLink", "링크 누락 후보");
	case EDT2FragGrade::Unmapped:      return LOCTEXT("GradeUnmapped", "매핑되지 않은 시트 컬럼");
	default:                           return LOCTEXT("GradeSkipped", "스킵");
	}
}

FString SDT2FragToolWidget::BuildSheetStatusLine() const
{
	const UDataTable* Catalog = Params ? Params->Catalog.LoadSynchronous() : nullptr;
	if (!Catalog || !Catalog->RowStruct
		|| !Catalog->RowStruct->IsChildOf(FInv_ItemCatalogRow::StaticStruct()))
	{
		return FString();
	}

	TMap<FString, int32> Counts;
	for (const TPair<FName, uint8*>& Pair : Catalog->GetRowMap())
	{
		const FInv_ItemCatalogRow* Row = reinterpret_cast<const FInv_ItemCatalogRow*>(Pair.Value);
		const FString Key = Row->SourceSheet.IsNone()
			? TEXT("(미기록)")
			: Row->SourceSheet.ToString();
		Counts.FindOrAdd(Key) += 1;
	}

	const UDT2FragMappingAsset* Mapping = Params->Mapping.LoadSynchronous();
	const FString ThisSheet = Mapping ? Mapping->SheetName : FString();

	TArray<FString> Parts;
	for (const TPair<FString, int32>& Pair : Counts)
	{
		Parts.Add(FString::Printf(TEXT("%s %d행%s"),
			*Pair.Key, Pair.Value,
			Pair.Key == ThisSheet ? TEXT(" [이번 실행]") : TEXT("")));
	}
	Parts.Sort();

	return FString::Printf(TEXT("시트별 현황  %s"), *FString::Join(Parts, TEXT(" · ")));
}

void SDT2FragToolWidget::RebuildResultPanel()
{
	if (!ResultBox.IsValid())
	{
		return;
	}

	ResultBox->ClearChildren();

	ResultBox->AddSlot().AutoHeight().Padding(2.f)
	[
		SNew(STextBlock).Text(FText::FromString(SheetSummary))
	];

	ResultBox->AddSlot().AutoHeight().Padding(2.f)
	[
		SNew(STextBlock).Text(FText::FromString(BuildSheetStatusLine()))
	];

	static const EDT2FragGrade Order[] = {
		EDT2FragGrade::Failed,
		EDT2FragGrade::Warning,
		EDT2FragGrade::Created,
		EDT2FragGrade::FragmentAdded,
		EDT2FragGrade::LinkMissing,
		EDT2FragGrade::Unmapped,
		EDT2FragGrade::Success,
		EDT2FragGrade::Skipped
	};

	for (const EDT2FragGrade Grade : Order)
	{
		const int32 Count = CurrentPlan.Report.CountOf(Grade);
		if (Count == 0)
		{
			continue;
		}

		ResultBox->AddSlot().AutoHeight().Padding(2.f)
		[
			SNew(STextBlock).Text(FText::Format(
				LOCTEXT("GradeLine", "{0} : {1}건"), GradeToText(Grade), FText::AsNumber(Count)))
		];

		// 실패 · 주의 · 링크 누락 후보 · 미매핑 컬럼은 항목을 펼친다.
		// 앞의 둘은 조치가 필요하고, 뒤의 둘은 어느 대상인지가 정보의 전부라 개수만으로는 쓸모가 없다.
		if (Grade != EDT2FragGrade::Failed
			&& Grade != EDT2FragGrade::Warning
			&& Grade != EDT2FragGrade::LinkMissing
			&& Grade != EDT2FragGrade::Unmapped)
		{
			continue;
		}

		for (const FDT2FragResultEntry& Entry : CurrentPlan.Report.Entries)
		{
			if (Entry.Grade != Grade)
			{
				continue;
			}

			const FString RowLabel = Entry.RowName.IsNone()
				? FString()
				: Entry.RowName.ToString() + TEXT("  ");

			ResultBox->AddSlot().AutoHeight().Padding(16.f, 1.f, 2.f, 1.f)
			[
				SNew(STextBlock).Text(FText::FromString(FString::Printf(
					TEXT("%s%s  %s"), *RowLabel, *Entry.Target, *Entry.Detail)))
			];
		}
	}
}

void SDT2FragToolWidget::UpdateStaleState()
{
	if (!bHasPlan)
	{
		return;
	}

	if (Params->SheetCsvPath.FilePath != LoadedSheetPath
		|| Params->Catalog.ToSoftObjectPath() != LoadedCatalogPath
		|| Params->Mapping.ToSoftObjectPath() != LoadedMappingPath)
	{
		bStale = true;
		return;
	}

	const FDateTime Now = IFileManager::Get().GetTimeStamp(*LoadedSheetPath);
	if (Now != LoadedSheetTimestamp)
	{
		bStale = true;
	}
}

bool SDT2FragToolWidget::IsApplyEnabled() const
{
	return bHasPlan && !CurrentPlan.bBlocked && !bStale;
}

FReply SDT2FragToolWidget::OnApplyClicked()
{
	const FDT2FragReport Result = FDT2FragApplier::Execute(CurrentPlan, Params);

	CurrentPlan.Report = Result;

	// 적용 후 계획은 낡았다. 다시 Load 해야 한다.
	CurrentPlan.Actions.Reset();
	bHasPlan = false;

	SheetSummary = FString::Printf(
		TEXT("적용 완료. 다시 확인하려면 Load 를 누른다. (되돌리기는 SVN revert 뿐이다)"));

	RebuildResultPanel();
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

#endif
