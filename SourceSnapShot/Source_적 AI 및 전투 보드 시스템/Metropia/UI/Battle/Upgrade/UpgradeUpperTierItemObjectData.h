#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UpgradeUpperTierItemObjectData.generated.h"

class UMetropiaUpgradeSpatial;

/**
 * @brief		상위 제작 목록의 CommonListView에 들어가는 데이터 객체
 * @author		이창진
 */
UCLASS()
class METROPIA_API UUpgradeUpperTierItemObjectData : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly)
	FName RecipeRowName = NAME_None;

	UPROPERTY(BlueprintReadOnly)
	FName SourceItemId = NAME_None;

	UPROPERTY(BlueprintReadOnly)
	FName ResultItemId = NAME_None;

	UPROPERTY(BlueprintReadOnly)
	bool bCanCraft = false;

	UPROPERTY(BlueprintReadOnly)
	int32 ResultTier = 0;

	UPROPERTY(BlueprintReadOnly)
	FText DisplayName;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> ItemIcon = nullptr;

	UPROPERTY()
	TWeakObjectPtr<UMetropiaUpgradeSpatial> OwnerUpgradeSpatial;
};
