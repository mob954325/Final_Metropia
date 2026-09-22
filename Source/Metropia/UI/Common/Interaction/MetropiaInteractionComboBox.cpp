#include "MetropiaInteractionComboBox.h"

#include "CommonListView.h"
#include "MetropiaInteractionEntryData.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"

UMetropiaInteractionEntryData* UMetropiaInteractionComboBox::AddElement(FText& BehaviourText)
{
	UMetropiaInteractionEntryData* NewData = NewObject<UMetropiaInteractionEntryData>(this);
	NewData->EntryDisplayName = BehaviourText;
	
	
	return NewData;
}

bool UMetropiaInteractionComboBox::RemoveElement(UMetropiaInteractionEntryData* ElementData)
{
	if (IsValid(ElementData))
	{
		CommonListView_Elements->RemoveItem(ElementData);
	}
	
	UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("RemoveElement::Element Data Not Valid!!"));
	return false;
}
