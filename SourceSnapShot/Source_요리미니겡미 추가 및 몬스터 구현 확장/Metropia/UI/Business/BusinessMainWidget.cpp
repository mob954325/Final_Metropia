#include "BusinessMainWidget.h"
#include "Metropia/UI/Overlay/BaseWidget.h"

void UBusinessMainWidget::SetBaseWidget(UBaseWidget* Widget)
{
	if (IsValid(Widget))
		BaseWidgetRef = Widget;
}

UBaseWidget* UBusinessMainWidget::GetBaseWidget()
{
	if (BaseWidgetRef)
		return BaseWidgetRef;
	
	return nullptr;
}