#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardTypeDatas.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaBoardGraphComponent.generated.h"

class AMetropiaBattleBoardPlatformActor;

/**
 * @struct TMap에 사용할 value값
 * @authors 이성호
 * @brief 리플렉션 대상이 중첩된 대상을 지원하지 않아서 따로 리플렉션되는 구조체를 정의하고 value로 추가한다.
 */
USTRUCT()
struct FStationPlatformArray
{
	GENERATED_BODY()
	
	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>> Platforms;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaBoardGraphComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaBoardGraphComponent();

	// 플랫폼 엑터 수집을 확인한다.
	void EnsureInitialized();

	const TMap<EStationLineType, FStationPlatformArray>& GetPlatformMap() const;

	// 시작점에서 도착점으로 이동할 수 있는지 확인하는 함수
	bool CheckCanReachToDestination(
		const FSubwayLocationData& StartData,
		const FSubwayLocationData& DestinationData,
		int32 MoveCount) const;

	// 현재 위치로부터 범위만큼 플랫폼 엑터들 얻기
	TArray<AMetropiaBattleBoardPlatformActor*> GetPlatformsInRange(
		const FSubwayLocationData& CurrentLocationData,
		int32 Range) const;

	// BFS으로 start->end까지 가는데 거치는 배열 구하는 함수
	bool FindPathBFS(
		const FSubwayLocationData& StartLocationData,
		const FSubwayLocationData& EndLocationData,
		TArray<FSubwayLocationData>& OutPath) const;

	AMetropiaBattleBoardPlatformActor* FindPlatform(EStationLineType LineType, FName AreaName) const;

private:
	// 플랫폼 엑터 등록
	void RegisterPlatform(AMetropiaBattleBoardPlatformActor* Platform);

	UPROPERTY(VisibleAnywhere)
	TMap<EStationLineType, FStationPlatformArray> PlatformMap;

	UPROPERTY()
	bool bEnsureInitialized = false;
};
