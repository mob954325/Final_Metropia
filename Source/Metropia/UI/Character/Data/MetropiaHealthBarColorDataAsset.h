/*
* [260927] 체력바 채움 색상 단계와 기본색을 관리하는 데이터 에셋 추가
* @date 2026-09-27
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaHealthBarColorDataAsset.generated.h"

// 체력 비율(0~1) 임계값과 해당 구간의 채움 색상
USTRUCT(BlueprintType)
struct FHealthBarColorStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0", ClampMax="1.0"))
	float Threshold = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Color = FLinearColor::White;
};

UCLASS(BlueprintType)
class METROPIA_API UMetropiaHealthBarColorDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 어느 단계에도 해당하지 않을 때 사용할 채움 색상
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health|Color")
	FLinearColor DefaultFillColor = FLinearColor::Red;

	// 체력 비율 이하인 단계 중 가장 낮은 임계값의 색상을 적용한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health|Color")
	TArray<FHealthBarColorStep> FillColorSteps;
};
