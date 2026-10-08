#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyDatas.h"
#include "Engine/DataAsset.h"
#include "MetropiaEnemyStatsDataAsset.generated.h"

/**
 * @brief 적 기본 정보가 있는 데이터 에셋 
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemyStatsDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FEnemyStats EnemyStats;
};
