#include "MetropiaInteractionEntryWidget.h"

#include "MetropiaInteractionEntryData.h"
#include "Components/TextBlock.h"

void UMetropiaInteractionEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	CachedElementModel = Cast<UMetropiaInteractionEntryData>(ListItemObject);
	
	// 위젯 내용물 채우기
	if (auto* Model = CachedElementModel.Get())
	{
		if (IsValid(TextBlock_EntryText))
			TextBlock_EntryText->SetText(Model->EntryDisplayName); 
	}
}
