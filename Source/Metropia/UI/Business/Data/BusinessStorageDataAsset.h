/**
 * @class 경영 창고와 인벤토리 표시에 사용되는 데이터입니다.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BusinessStorageDataAsset.generated.h"

UCLASS()
class METROPIA_API UBusinessStorageDataAsset : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ItemIconTextureDirectoryPath = TEXT("/Game/Assets/UI/Inventory/ItemIcon");
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString ProfileIconTextureDirectoryPath = TEXT("/Game/Assets/UI/Business/ProfileIcon");
};
