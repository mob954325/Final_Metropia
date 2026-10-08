#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaNiagaraSettings.generated.h"

class UMetropiaNiagaraDataAsset;

/**
 * @brief 게임 나이아가라 세팅 클래스
 * @author 이성호
 * @details 프로젝트 세팅에서 지정할 수 있는 나이아가라 세팅용 클래스
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaNiagaraSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 게임에서 사용할 나이아가라 데이터 모음
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Niagara")
	TSoftObjectPtr<UMetropiaNiagaraDataAsset> DefaultNiagaraDataAsset;
};
