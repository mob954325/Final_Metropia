#include "MetropiaNiagaraManagerEditor.h"

#if WITH_EDITOR

#include "SMetropiaNiagaraManagerWidget.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/Docking/TabManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "MetropiaNiagaraManagerEditor"

namespace MetropiaNiagaraManagerEditor
{
	const FName TabName(TEXT("MetropiaNiagaraManager"));
}

void FMetropiaNiagaraManagerEditor::Register()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		MetropiaNiagaraManagerEditor::TabName,
		FOnSpawnTab::CreateRaw(this, &FMetropiaNiagaraManagerEditor::SpawnNiagaraManagerTab)
	)
	.SetDisplayName(LOCTEXT("TabDisplayName", "Metropia Niagara Manager"))
	.SetTooltipText(LOCTEXT("TabTooltip", "Open the Metropia niagara manager."))
	.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FMetropiaNiagaraManagerEditor::RegisterMenus)
	);
}

void FMetropiaNiagaraManagerEditor::Unregister()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(MetropiaNiagaraManagerEditor::TabName);
}

TSharedRef<SDockTab> FMetropiaNiagaraManagerEditor::SpawnNiagaraManagerTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SMetropiaNiagaraManagerWidget)
		];
}

void FMetropiaNiagaraManagerEditor::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* WindowMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& Section = WindowMenu->FindOrAddSection("WindowLayout");

	Section.AddMenuEntry(
		"OpenMetropiaNiagaraManager",
		LOCTEXT("OpenMenuLabel", "Metropia Niagara Manager"),
		LOCTEXT("OpenMenuTooltip", "Open the Metropia niagara manager."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FMetropiaNiagaraManagerEditor::OpenNiagaraManager))
	);
}

void FMetropiaNiagaraManagerEditor::OpenNiagaraManager()
{
	FGlobalTabmanager::Get()->TryInvokeTab(MetropiaNiagaraManagerEditor::TabName);
}

#undef LOCTEXT_NAMESPACE

#endif
