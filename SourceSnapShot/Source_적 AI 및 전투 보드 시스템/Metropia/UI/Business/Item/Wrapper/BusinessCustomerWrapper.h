/**
 * @class 손님 전용 Wrapper입니다. 아이템으로 취급합니다.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "BusinessCustomerWrapper.generated.h"

UCLASS()
class METROPIA_API UBusinessCustomerWrapper : public UBusinessItemWrapperBase
{
	GENERATED_BODY()

public:
	UBusinessCustomerWrapper();

	UPROPERTY(BlueprintReadOnly)
	FBusinessCustomerData RowData;

	virtual FName GetItemDisplayName() const override;
	virtual FText GetItemDescription() const override;
	virtual FString GetItemImageName() const override;
	virtual UBusinessItemWrapperBase* CreateCopy(UObject* Outer) const override;
};
