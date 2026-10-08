/**
* @class 인트로씬 대사 보여주는 데이터들
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DescriptionTableRow.generated.h"


USTRUCT(BlueprintType)
struct METROPIA_API FDescriptionTableRow : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Description;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ImageName;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bUseImage;
};
