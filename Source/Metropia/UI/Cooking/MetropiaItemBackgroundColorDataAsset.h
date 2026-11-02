/*
* [261028] 주문 재료와 소지 슬롯이 공유하는 아이템 태그별 배경색 데이터 추가
* @date 2026-10-28
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MetropiaItemBackgroundColorDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMetropiaItemBackgroundColorRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Color")
	FLinearColor BackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Color")
	FGameplayTagContainer ItemTypes;
};

UCLASS(BlueprintType)
class METROPIA_API UMetropiaItemBackgroundColorDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Color")
	FLinearColor DefaultBackgroundColor = FLinearColor::White;

	// 동일 태그가 중복 등록되면 배열의 첫 번째 규칙을 적용한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Color")
	TArray<FMetropiaItemBackgroundColorRule> ColorRules;

	UFUNCTION(BlueprintPure, Category="Item|Color")
	FLinearColor GetBackgroundColor(FGameplayTag ItemType) const;
};
