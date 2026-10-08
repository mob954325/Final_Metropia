#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBattleBoardMapManagerActor.generated.h"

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

/**
 * @class 월드의 지하철 맵 엑터를 관리하는 매니저 엑터 클래스
 * @authors 이성호
 * @brief SubwayPlatformActor를 각 EStationLineType 개수에 따라 배열로 관리한다.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardMapManagerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardMapManagerActor();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;

	// 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
	FVector GetRandomSpawnLocation(EStationLineType& outType, AMetropiaBattleBoardPlatformActor*& outPlatform);

	// 지하철 선에 대한 플랫폼 배열 맵
	UPROPERTY(VisibleAnywhere)
	TMap<EStationLineType, FStationPlatformArray> platformMap;
	
	// 엑터 수집을 확인한다 ( bEnsureInitialized 체크 )
	UFUNCTION()
	void EnsureInitialized(); 
	
private:
	
	// 플랫폼 엑터 등록
	void RegisterPlatform(AMetropiaBattleBoardPlatformActor* platform);
	
	UPROPERTY()
	bool bEnsureInitialized = false;
};
