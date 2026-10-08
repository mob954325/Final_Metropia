#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaNiagaraTypes.h"
#include "MetropiaNiagaraDataAsset.generated.h"

/**
 * @brief MetropiaNiagaraEntry 모음 DataAsset
 * @author 이성호
 * @details 실제 게임에서 사용할 나이아가라 데이터 모음이다.
 *			해당 에셋 데이터를 생성하고 ProjectSettings에 DefaultNiagaraDataAsset로 추가하여 사용한다.
 */
UCLASS()
class METROPIA_API UMetropiaNiagaraDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FMetropiaNiagaraEntry> NiagaraEntries;
};
