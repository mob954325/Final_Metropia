/**
 * @class 결과미리보기의 파라미터게이지 보여주는위젯
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaParameterGuageContainer.generated.h"

class UMetropiaInfluenceGuageWidget;
class UHorizontalBox;
class UMetropiaParameterGuage;
class USpacer;

UCLASS()
class METROPIA_API UMetropiaParameterGuageContainer : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativePreConstruct() override;
	
	UFUNCTION(BlueprintCallable)
	int32 SetInfluenceLevel(int32 SetLevel);
	
	UFUNCTION(BlueprintCallable)
	int32 GetInfluenceLevel();
	
	UFUNCTION(BlueprintCallable)
	int32 GetMaxInfluenceLevel();
	
	UFUNCTION(BlueprintCallable)
	bool SetParameterPercent(const FString& Name, float Value);
	
	UFUNCTION(BlueprintCallable)
	float GetParameterPercent(const FString& Name, bool Check);
protected:
	// 변수
	UPROPERTY(EditAnywhere, Category="Parameter")
	FString TasteParameterName;
	
	UPROPERTY(EditAnywhere, Category="Parameter")
	FString NutrientParameterName;
	
	UPROPERTY(EditAnywhere, Category="Parameter")
	int32 MaxInfluenceLevel = 5;
	
	UPROPERTY(EditAnywhere, Category="Parameter")
	int32 MinInfluenceLevel = 0;
	
	// 위젯 바인드
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaInfluenceGuageWidget> InfluenceGuage;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaParameterGuage> ParameterGuage_Taste;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaParameterGuage> ParameterGuage_Nutriant;
	
private:
	// 파라미터 이름으로 찾는 맵
	TMap<FString, TObjectPtr<UMetropiaParameterGuage>> ParameterMap;
	
	int32 CurrentInfluenceLevel = 0;
private:
	// TODO::파라미터 게이지 설정 함수 만들고 PreConstruct에서 실행하기
	void SetUpParameters();
};
