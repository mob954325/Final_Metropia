#include "BusinessFoodDragDropOperation.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"

UBusinessItemWrapperBase* UBusinessFoodDragDropOperation::GetItemWrapperBase()
{
	return Cast<UBusinessItemWrapperBase>(Payload);
}
