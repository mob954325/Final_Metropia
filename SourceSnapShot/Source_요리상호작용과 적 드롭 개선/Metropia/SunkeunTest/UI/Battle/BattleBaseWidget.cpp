#include "BattleBaseWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

#include "Metropia/UI/SystemMenu/MetropiaSystemMenuWidget.h"

void UBattleBaseWidget::CreateSystemMenu()
{
	Super::CreateSystemMenu();
	
	if (SystemMenuWidget)
	{
		WidgetStack_MenuStack->AddWidget<UMetropiaSystemMenuWidget>(SystemMenuWidget);
	}
	
}
