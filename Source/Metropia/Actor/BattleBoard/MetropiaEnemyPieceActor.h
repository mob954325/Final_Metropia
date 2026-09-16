#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaEnemyPieceActor.generated.h"

/**
 * @brief 보드에 적 위치를 표시할 엑터
 * @authors 이성호
 * @details PVPEnemy 의 위치를 보드에 표시하는 엑터
 */
UCLASS()
class METROPIA_API AMetropiaEnemyPieceActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaEnemyPieceActor();

protected:
	virtual void BeginPlay() override;

public:	
	void SetLocationByData(const FSubwayLocationData& data);
};
