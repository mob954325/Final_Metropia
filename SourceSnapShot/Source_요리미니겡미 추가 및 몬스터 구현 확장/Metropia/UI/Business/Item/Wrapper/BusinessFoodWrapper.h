/**
 * @class 음식 아이템 전용 Wrapper입니다.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "BusinessFoodWrapper.generated.h"

UCLASS()
class METROPIA_API UBusinessFoodWrapper : public UBusinessItemWrapperBase
{
	GENERATED_BODY()

public:
	UBusinessFoodWrapper();

	UPROPERTY(BlueprintReadOnly)
	FBusinessFoodData RowData;

	virtual FName GetItemDisplayName() const override;
	virtual FText GetItemDescription() const override;
	virtual FString GetItemImageName() const override;
	virtual UBusinessItemWrapperBase* CreateCopy(UObject* Outer) const override;
};
