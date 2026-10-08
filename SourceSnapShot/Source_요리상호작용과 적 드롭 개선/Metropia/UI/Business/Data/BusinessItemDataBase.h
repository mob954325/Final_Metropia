/**
 * @class 경영에 사용되는 창고 아이템 데이터
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BusinessItemDataBase.generated.h"

// 기본형 아이템데이터
USTRUCT(BlueprintType)
struct METROPIA_API FBusinessItemDataBase : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName Name = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Description;
};

// 재료 아이템데이터
USTRUCT(BlueprintType)
struct METROPIA_API FBusinessIngredientData : public FBusinessItemDataBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Weight = 0.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> Origin;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Taste;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Influence;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Nutrient;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> DropMonster;
	
	// 데이터테이블에는 에셋 경로가 아닌 Texture2D 에셋 이름만 저장합니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ImageName;
};

// 음식 아이템데이터
USTRUCT(BlueprintType)
struct METROPIA_API FBusinessFoodData : public FBusinessItemDataBase
{
	GENERATED_BODY();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> Recipe;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ImageName;
};

// 손님 아이템데이터
USTRUCT(BlueprintType)
struct METROPIA_API FBusinessCustomerData : public FBusinessItemDataBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Weight = 0.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> Origin;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Taste;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Influence;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Nutrient;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FName> DropMonster;
	
	// 데이터테이블에는 에셋 경로가 아닌 Texture2D 에셋 이름만 저장합니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ImageName;
};