#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardNodeData.h"
#include "MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBattleBoardPlatformActor.generated.h"

class AMetropiaBattleBoardMapNodeActor;
class UDebugDrawStringComponent;

/**
 * @class 월드에 배치하는 지하철 역에 해당하는 엑터 클래스
 * @authors 이성호
 * @brief 지하철 호선 타입과 기본 데이터를 가지고 있으며 SubwayMapManager 클래스가 관리한다.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardPlatformActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardPlatformActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	
	void SetMiniMapNodeActor(AMetropiaBattleBoardMapNodeActor* nodeActor);
	AMetropiaBattleBoardMapNodeActor* GetMiniMapNodeActor();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EStationLineType StationLineType = EStationLineType::Green;
	
	// 위치로 연결된 노드 엑터 모음 ( 월드에서 지정 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station Data") // note : 카테고리가 겹치면 안보이니까 더 명확한 이름으로 작성해야함.
	TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>> ConnectedPlatformActors;
	
	// 해당 엑터가 가지고 있는 기본 정보
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station Data")
	FMetropiaBattleBoardNodeData NodeData;
	
#if WITH_EDITOR
	virtual bool ShouldTickIfViewportsOnly() const override;
#endif	
	
private:
	void DrawConnectedPlatforms(TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>>& connectedPlatforms, FColor lineColor);
	
	// 플랫폼과 연관된 미니맵 노드 엑터
	UPROPERTY(visibleAnywhere, BlueprintReadOnly, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaBattleBoardMapNodeActor> miniMapNodeActor;
};
