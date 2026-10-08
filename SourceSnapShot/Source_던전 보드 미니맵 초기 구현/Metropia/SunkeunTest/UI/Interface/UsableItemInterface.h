// By Gorange

#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Business/Data/Item.h"
#include "UObject/Interface.h"
#include "UsableItemInterface.generated.h"

/*
 * 사용 가능한 아이템이 구현할 인터페이스입니다.
 * 실제 사용 처리 책임은 이 인터페이스 구현체가 가집니다.
 */
UINTERFACE(Blueprintable)
class METROPIA_API UUsableItemInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IUsableItemInterface
{
	GENERATED_BODY()

public:
	
	// 아이템 사용에 성공하면 true를 반환하고, 필요하면 아이템 데이터를 직접 갱신합니다.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Item")
	bool UseItem(FItemData& InOutItemData);
};
