#include "MetropiaItemActor.h"
#include "Items/Components/Inv_ItemComponent.h"

AMetropiaItemActor::AMetropiaItemActor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	ItemComponent = CreateDefaultSubobject<UInv_ItemComponent>("ItemComponent");
}