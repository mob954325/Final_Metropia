/**
 * @class : 레시피제작 가마솥 위젯입니다.
 * @authors : 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../../Data/KettleIngredientEntry.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"
#include "Metropia/UI/Business/Recipe/Inventory/BusinessInventory.h"
#include "MetropiaKettleWidget.generated.h"

class UMetropiaKettleDetailWidget;
class UBusinessStorageController;
class UBusinessIngredientWrapper;
class UCanvasPanel;
class UButton;
class UImage;
class UTextBlock;
class UTexture2D;

struct FBusinessFoodRecipeCache
{
	FBusinessFoodData FoodData;
	TMap<FName, int32> RequiredIngredientCountMap;
	int32 RequiredIngredientTotalCount = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKettleUpdatedSignature,
	const TArray<FKettleIngredientEntry>&, DroppedIngredients);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCurrentFoodUpdatedSignature);

UCLASS()
class METROPIA_API UMetropiaKettleWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Recipe|Kettle")
	bool TryDropIngredient(UBusinessIngredientWrapper* IngredientWrapper, const FVector2D& ScreenPosition, UUserWidget* DroppedWidget);

	UFUNCTION(BlueprintCallable, Category = "Recipe|Kettle")
	void ClearDroppedIngredients();
	
	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	TArray<FKettleIngredientEntry> GetDroppedIngredients() const { return DroppedIngredients; }

	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	bool HasCurrentFood() const { return bHasCurrentFood; }

	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	bool IsCurrentFoodFailFood() const;

	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	FName GetCurrentFoodRowName() const { return CurrentFoodRowName; }

	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	FBusinessFoodData GetCurrentFoodData() const { return CurrentFoodData; }

	UFUNCTION(BlueprintPure, Category = "Recipe|Kettle")
	UTexture2D* GetCurrentFoodIconTexture() const;

	UFUNCTION(BlueprintCallable, Category = "Recipe|Kettle")
	void AddFood(bool IsSucceed);
	
	UPROPERTY(BlueprintAssignable)
	FOnKettleUpdatedSignature OnKettleUpdated;

	UPROPERTY(BlueprintAssignable)
	FOnCurrentFoodUpdatedSignature OnCurrentFoodUpdated;
	
	// 요리 실행 버튼입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UButton> CookButton;
	
protected:
	virtual void NativeConstruct() override;

	// 가마솥 세부 정보 위젯입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaKettleDetailWidget> WBP_KettleDetail;

	// 가마솥 상태를 초기화하는 버튼입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UButton> ResetButton;

	// 가마솥 이미지를 표시하는 위젯입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> KettleImage;
	
	// 가마솥 캔버스 위젯입니다. 재료 아이콘가두기용입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> KettleCanvas;

	// 요리 버튼에 표시되는 텍스트입니다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> CookButtonText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Kettle")
	FVector2D DroppedIngredientSize = FVector2D(64.0f, 64.0f);

	// 완성 Food의 ImageName과 조합해서 Texture2D를 찾을 기본 경로입니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Kettle")
	FString FoodIconTextureDirectoryPath = TEXT("/Game/Assets/UI/Business/ItemIcon");

	// 실패한 음식의 RowName
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Kettle")
	FName FailFoodRowName = TEXT("food_000");
	
private:
	UBusinessInventory* FindBusinessInventoryFromWrapper(const UBusinessItemWrapperBase* ItemWrapper);
	void RegisterStorageController();
	void BuildFoodRecipeCache();
	
	void ThrowAwayKettle();
	void UpdateCurrentFoodResult();
	void ClearCurrentFoodResult();
	bool TrySetCurrentFoodResultByRowName(FName FoodRowName);
	void AddDroppedIngredientCount(FName IngredientRowName);
	void ResetDroppedIngredientCounts();
	void UpdateCookButtonEnabled();
	TMap<FName, int32> BuildRequiredIngredientCountMap(const TArray<FName>& Recipe, int32& OutRequiredIngredientTotalCount) const;
	bool IsRecipeSatisfied(const FBusinessFoodRecipeCache& FoodRecipeCache) const;
	UTexture2D* LoadFoodIconTexture(const FString& ImageName) const;
	FString BuildFoodIconTextureObjectPath(const FString& ImageName) const;
	
	UPROPERTY(Transient)
	TArray<FKettleIngredientEntry> DroppedIngredients;

	TMap<FName, int32> DroppedIngredientCountMap;
	TMap<FName, FBusinessFoodRecipeCache> FoodRecipeCacheMap;
	TArray<FName> FoodRecipeCacheRowNames;

	UPROPERTY(Transient)
	FName CurrentFoodRowName = NAME_None;

	UPROPERTY(Transient)
	FBusinessFoodData CurrentFoodData;

	UPROPERTY(Transient)
	bool bHasCurrentFood = false;

	UPROPERTY(Transient)
	bool bFoodRecipeCacheBuilt = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<UBusinessStorageController> StorageController;
};
