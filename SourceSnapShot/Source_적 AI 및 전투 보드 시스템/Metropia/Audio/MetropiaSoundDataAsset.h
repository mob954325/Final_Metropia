#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaSoundTypes.h"
#include "MetropiaSoundDataAsset.generated.h"

/**
 * @brief MetropiaSoundEnty 모음 DataAsset
 * @author 이성호
 * @details 실제 게임에서 사용할 사운드 데이터 모음이다.
 *			해당 에셋 데이터를 생성하고 ProjectSettings에 DefaultSoundDataAsset로 추가하여 사용한다.
 */
UCLASS()
class METROPIA_API UMetropiaSoundDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FMetropiaSoundEntry> SoundEntries;
};
