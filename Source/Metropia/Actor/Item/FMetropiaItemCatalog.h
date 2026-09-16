#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "FMetropiaItemCatalog.generated.h"

/**
 * @brief	전체 아이템 카탈로그용 데이터 테이블 Row입니다.
 * @author	강성근
 * @details
 *  		이 테이블은 RowName 기준 액터 클래스를 제공합니다.
 */

USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaItemCatalog : public FTableRowBase
{
	GENERATED_BODY();
	
	// 월드에 스폰하거나 Manifest를 읽을 Actor Class입니다. 재료/음식은 비워둘 수 있습니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|ItemCatalog")
	TSubclassOf<AActor> ItemActorClass = nullptr;
};
