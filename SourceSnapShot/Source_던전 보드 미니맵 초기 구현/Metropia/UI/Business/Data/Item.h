// By Gorange

#pragma once

#include "CoreMinimal.h"
#include "Item.generated.h"

class UTexture2D;

/*
 * 퀵슬롯과 인벤토리에서 공용으로 사용할 아이템 데이터입니다.
 * 현재는 사용하지 않습니다 
 * 개별 사용효과나 속성은 인터페이스 구현으로 확장합니다.
 */
USTRUCT(BlueprintType)
struct FItemData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 ItemCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TObjectPtr<UTexture2D> ItemIconTexture = nullptr;
};
