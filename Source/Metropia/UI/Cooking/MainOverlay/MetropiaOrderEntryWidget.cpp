#include "MetropiaOrderEntryWidget.h"

#include "CommonListView.h"
#include "Model/OrderEntryObject.h"

void UMetropiaOrderEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	
	auto* ModelObject = Cast<UOrderEntryObject>(ListItemObject);
	
	if (IsValid(ModelObject))
	{
		// TODO::이미지를 설정한다
		
		// TODO::스트레스 게이지의 Value를 정한다.
	
		// TODO::Ingredients 리스트뷰 설정한다.
		for (auto& ingredient : ModelObject->Model_Ingredients)
		{
			CommonListView_Ingredients->AddItem(ModelObject);
		}
	}
	
}
