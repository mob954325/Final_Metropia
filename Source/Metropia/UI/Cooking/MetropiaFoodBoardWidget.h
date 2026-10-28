/*
* [261022] 음식 게시판 6개 모듈 BindWidget 및 아이템 카탈로그 연동
* @date 2026-10-22
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaFoodBoardWidget.generated.h"

class UDataTable;
class UImage;
class UTextBlock;

/**
 * @brief RowName 순서대로 6개 음식 모듈에 아이템 카탈로그 내용을 표시한다.
 */
UCLASS()
class METROPIA_API UMetropiaFoodBoardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UMetropiaFoodBoardWidget(const FObjectInitializer& ObjectInitializer);

	// 정확히 6개의 RowName을 받아 01~06 모듈 순서로 갱신한다.
	UFUNCTION(BlueprintCallable, Category = "Cooking|FoodBoard")
	bool SetFoodRows(UDataTable* InItemCatalogDataTable, const TArray<FName>& InRowNames);

	UFUNCTION(BlueprintCallable, Category = "Cooking|FoodBoard")
	void RefreshFoodBoard();

	UPROPERTY(EditDefaultsOnly , Category = "Cooking|FoodBoard")
	FText UnitText;
protected:
	virtual void NativePreConstruct() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cooking|FoodBoard",
		meta = (ExposeOnSpawn = "true", RequiredAssetDataTags = "RowStructure=/Script/Inventory.Inv_ItemCatalogRow"))
	TObjectPtr<UDataTable> ItemCatalogDataTable;

	// 배열 순서: 첫째 행 좌/우, 둘째 행 좌/우, 셋째 행 좌/우.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, EditFixedSize, Category = "Cooking|FoodBoard",
		meta = (ExposeOnSpawn = "true"))
	TArray<FName> FoodRowNames;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_01;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_01;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_01;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_01;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_02;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_02;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_02;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_02;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_03;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_03;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_03;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_03;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_04;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_04;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_04;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_04;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_05;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_05;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_05;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_05;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage_06;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DisplayNameText_06;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText_06;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceText_06;

private:
	static constexpr int32 FoodModuleCount = 6;
};

