/**
 * @class : 솥 위젯의 지상/지하 표현하는 위젯입니다
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../../Data/KettleIngredientEntry.h"
#include "MetropiaKettleDetailWidget.generated.h"

class UTextBlock;
class UMetropiaGuageBar;

UCLASS()
class METROPIA_API UMetropiaKettleDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintCallable)
	void UpdateOriginDetail(const TArray<FKettleIngredientEntry>& KettleIngredientEntries);

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> WBP_GuageBar;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> OriginText;

private:
	void SetOriginDetail(float OriginPercent, const FText& OriginDisplayText) const;
	bool IsUpgroundOrigin(const FName OriginName) const;
	bool IsUndergroundOrigin(const FName OriginName) const;
};
