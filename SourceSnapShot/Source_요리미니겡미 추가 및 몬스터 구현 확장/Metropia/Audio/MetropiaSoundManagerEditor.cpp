#include "MetropiaSoundManagerEditor.h"

#if WITH_EDITOR

#include "SMetropiaSoundManagerWidget.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/Docking/TabManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "MetropiaSoundManagerEditor"

namespace MetropiaSoundManagerEditor
{
	const FName TabName(TEXT("MetropiaSoundManager"));
}

void FMetropiaSoundManagerEditor::Register()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		MetropiaSoundManagerEditor::TabName,
		FOnSpawnTab::CreateRaw(this, &FMetropiaSoundManagerEditor::SpawnSoundManagerTab)
	)
	.SetDisplayName(LOCTEXT("TabDisplayName", "Metropia Sound Manager"))
	.SetTooltipText(LOCTEXT("TabTooltip", "Open the Metropia sound manager."))
	.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FMetropiaSoundManagerEditor::RegisterMenus)
	);
}

void FMetropiaSoundManagerEditor::Unregister()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(MetropiaSoundManagerEditor::TabName);
}

TSharedRef<SDockTab> FMetropiaSoundManagerEditor::SpawnSoundManagerTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SMetropiaSoundManagerWidget)
		];
}

void FMetropiaSoundManagerEditor::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* WindowMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& Section = WindowMenu->FindOrAddSection("WindowLayout");

	Section.AddMenuEntry(
		"OpenMetropiaSoundManager",
		LOCTEXT("OpenMenuLabel", "Metropia Sound Manager"),
		LOCTEXT("OpenMenuTooltip", "Open the Metropia sound manager."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FMetropiaSoundManagerEditor::OpenSoundManager))
	);
}

void FMetropiaSoundManagerEditor::OpenSoundManager()
{
	FGlobalTabmanager::Get()->TryInvokeTab(MetropiaSoundManagerEditor::TabName);
}

#undef LOCTEXT_NAMESPACE

#endif
