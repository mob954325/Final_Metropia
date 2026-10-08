/**
* @class : 요리재료 데이터를 표현하는 구조체입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "IngredientData.generated.h"

USTRUCT(BlueprintType)
struct METROPIA_API FIngredientData : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName Name;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Weight;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> Origin;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Taste;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Influence;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Nutrient;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Description;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> DropMonster;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FSoftObjectPath ImageName;
};