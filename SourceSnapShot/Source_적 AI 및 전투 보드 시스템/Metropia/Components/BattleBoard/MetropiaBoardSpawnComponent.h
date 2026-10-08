#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBoardSpawnComponent.generated.h"

class AMetropiaBattleBoardPlatformActor;
class UMetropiaBoardGraphComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaBoardSpawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaBoardSpawnComponent();

	// 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
	FVector GetRandomSpawnLocation(
		UMetropiaBoardGraphComponent* GraphComponent,
		bool bIsRivalSpawn,
		EStationLineType& OutType,
		AMetropiaBattleBoardPlatformActor*& OutPlatform);
};
