/**
 * @class 영업의 고객관련 데이터모음
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "BusinessCustomerData.generated.h"

UENUM(BlueprintType)
enum class EBusinessCustomerJobType : uint8
{
	None		UMETA(DisplayName = "없음"),
	Resident	UMETA(DisplayName = "거주민"),
	Hunter		UMETA(DisplayName = "헌터"),
};

UENUM(BlueprintType)
enum class EBusinessFoodType : uint8
{
	None		UMETA(DisplayName = "없음"),
	Meal		UMETA(DisplayName = "한끼식사형"),
	Survival	UMETA(DisplayName = "생존식형"),
	Mixed		UMETA(DisplayName = "혼합형"),
};

USTRUCT(BlueprintType)
struct FBusinessCustomerTableRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ImageName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EBusinessCustomerJobType Job = EBusinessCustomerJobType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText OrderDialogue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FName> RequestedFoodRowNames;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FName> PreferredOrigins;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<EBusinessFoodType> PreferredFoodTypes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 BaseRevenue = 0;
};