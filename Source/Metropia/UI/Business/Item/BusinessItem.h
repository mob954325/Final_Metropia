/**
 * @class : 퀵슬롯과 인벤토리에서 공용으로 사용할 아이템 데이터입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "../Data/BusinessItemType.h"
#include "BusinessItem.generated.h"

USTRUCT(BlueprintType)
struct METROPIA_API FBusinessItem
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Business|Item")
	TEnumAsByte<EBusinessItemType> ItemType = BusinessItemType_End;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Business|Item")
	FName RowName = NAME_None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Business|Item")
	int32 ItemCount = 0;
};
