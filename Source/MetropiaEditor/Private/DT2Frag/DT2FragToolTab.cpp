/*
* [260805] DT2Fragment 툴 탭 등록 클래스 신규 작성
*/

/**
 * @date	2026-08-05
 */

#include "DT2FragToolTab.h"

#if WITH_EDITOR

#include "Framework/Commands/UIAction.h"
#include "Framework/Docking/TabManager.h"
#include "SDT2FragToolWidget.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DT2FragToolTab"

namespace DT2FragToolTab
{
	const FName TabName(TEXT("MetropiaDT2FragTool"));
}

void FDT2FragToolTab::Register()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		DT2FragToolTab::TabName,
		FOnSpawnTab::CreateRaw(this, &FDT2FragToolTab::SpawnToolTab)
	)
	.SetDisplayName(LOCTEXT("TabDisplayName", "시트 → Fragment 반영"))
	.SetTooltipText(LOCTEXT("TabTooltip", "CSV 시트를 카탈로그와 아이템 BP에 반영한다."))
	.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FDT2FragToolTab::RegisterMenus)
	);
}

void FDT2FragToolTab::Unregister()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(DT2FragToolTab::TabName);
}

TSharedRef<SDockTab> FDT2FragToolTab::SpawnToolTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SDT2FragToolWidget)
		];
}

void FDT2FragToolTab::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = ToolsMenu->FindOrAddSection("Metropia");

	Section.AddMenuEntry(
		"OpenDT2FragTool",
		LOCTEXT("OpenMenuLabel", "시트 → Fragment 반영"),
		LOCTEXT("OpenMenuTooltip", "CSV 시트를 카탈로그와 아이템 BP에 반영한다."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FDT2FragToolTab::OpenTool))
	);
}

void FDT2FragToolTab::OpenTool()
{
	FGlobalTabmanager::Get()->TryInvokeTab(DT2FragToolTab::TabName);
}

#undef LOCTEXT_NAMESPACE

#endif
