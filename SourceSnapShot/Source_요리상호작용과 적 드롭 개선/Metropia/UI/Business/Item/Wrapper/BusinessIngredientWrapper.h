/**
 * @class 인벤토리, 아이템 엔트리위젯에 사용하기위해 만든 UObject 데이터레퍼입니다.
 * @authors 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "BusinessIngredientWrapper.generated.h"

class UMetropiaKettleWidget;

UCLASS()
class METROPIA_API UBusinessIngredientWrapper : public UBusinessItemWrapperBase
{
	GENERATED_BODY()
	
public:
	UBusinessIngredientWrapper();
	
	UPROPERTY(BlueprintReadOnly)
	FBusinessIngredientData RowData;

	virtual FName GetItemDisplayName() const override;
	virtual FText GetItemDescription() const override;
	virtual FString GetItemImageName() const override;

	void SetTargetKettle(UMetropiaKettleWidget* InTargetKettle);
	UMetropiaKettleWidget* GetTargetKettle() const;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<UMetropiaKettleWidget> TargetKettle;
};
