#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardNodeData.h"
#include "MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBattleBoardPlatformActor.generated.h"

class UArrowComponent;
class AMetropiaBattleBoardMapNodeActor;
class UDebugDrawStringComponent;
class AMetropiaDungeonPlacementActor;

/**
 * @class 지하철 맵을 표현하는 엑터 
 * @authors 이성호
 * @brief 지하철 호선 타입과 기본 데이터를 가지고 있으며 SubwayMapManager 클래스가 관리한다.
 * @details 
 *			[ 이전 내용 ]
 *			1. 지하철의 플랫폼 엑터 관리
 *		 	2. 캐릭터 이동관리
 *		 	3. 생성한 PVP 적 관리
 *		 	
 *		 	[ 260708 ]
 *		 	해당 엑터는 지하철 맵을 표현하기위한 액터입니다.
 *		 	실제 월드에 배치되는 엑터는 DungeonPlacementActor입니다. 
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardPlatformActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardPlatformActor();

	virtual void Tick(float DeltaTime) override;	
		
#if WITH_EDITOR
	virtual bool ShouldTickIfViewportsOnly() const override;
#endif
	
	// MiniMap
	void SetMiniMapNodeActor(AMetropiaBattleBoardMapNodeActor* nodeActor);
	AMetropiaBattleBoardMapNodeActor* GetMiniMapNodeActor() const;
	
	FVector GetMapLayoutLocation() const;      // 노선도 배치용, 보통 PlatformActor 위치
	FVector GetWorldPlacementLocation() const; // 실제 바닥 위치, DungeonPlacementActor 위치
	FVector GetSpawnLocation() const;      // 캐릭터 스폰/이동 위치, 기존 호환
	
	// Platform State
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	int32 GetPlatformStateFlag() const;
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	void SetPlatformStateFlag(EPlatformStateType stateType, bool bEnabled);
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	bool HasPlatformStateFlag(EPlatformStateType stateType) const;
	
	void AddOccupant(AActor* actor);
	void RemoveOccupant(AActor* actor);
	TArray<AActor*> GetOccupants() const;
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	int32 GetOccupantsCount() const;
	
	UFUNCTION(BlueprintPure, Category = "Platform|State")
	EBoardNodeType GetNodeType() const;
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	void SetActiveEscape(bool bIsActive);
	
	UFUNCTION(BlueprintPure, Category = "Platform|State")
	bool IsActiveEscapable() const;
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	const FMetropiaBattleBoardNodeData& GetNodeData() const;
	
	UFUNCTION(BlueprintCallable, Category = "Platform|State")
	void SetNodeData(FMetropiaBattleBoardNodeData nodeData);
	
	// 위치로 연결된 노드 엑터 모음 ( 월드에서 지정 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station Data")
	TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>> ConnectedPlatformActors;
	
	// 지하철 선 타입
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EStationLineType StationLineType = EStationLineType::Green;
	
	// 패트롤 그룹 지정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station Data")
	FGameplayTagContainer PatrolTags;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	// Replication
	UPROPERTY(ReplicatedUsing = OnRep_PlatformStateFlag, 
		EditAnywhere, BlueprintReadWrite, Category = "Station Data",
		meta = (Bitmask, BitmaskEnum = "/Script/Metropia.EPlatformStateType", 
				AllowPrivateAccess = true))
	int32 PlatformStateFlags = 0;
	
	UFUNCTION()
	void OnRep_PlatformStateFlag();
	
private:
	void RefreshPlatformState_Server();
	void ApplyMiniNodeVisual();
	
	//Debug
	void DrawConnectedPlatforms(TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>>& connectedPlatforms, FColor lineColor);
#if WITH_EDITOR
	void DrawStationName(const FVector& Location, FColor TextColor) const;
#endif
	
	// RuntimeState State
	UPROPERTY(visibleAnywhere, BlueprintReadOnly, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaBattleBoardMapNodeActor> miniMapNodeActor; // 플랫폼과 연관된 미니맵 노드 엑터
	
	// 해당 플랫폼 점유하고 있는 액터들 ( 서버 판정용 )
	UPROPERTY()
	TArray<AActor*> occupants;
	
	// 해당 엑터가 가지고 있는 기본 정보
	UPROPERTY(ReplicatedUsing = OnRep_NodeData, EditAnywhere, BlueprintReadWrite, Category = "Station Data", meta = (AllowPrivateAccess = true))
	FMetropiaBattleBoardNodeData NodeData;
	
	UFUNCTION()
	void OnRep_NodeData();
	
	// 해당 엑터가 참조하는 월드에 배치된 엑터
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station Data|Placement", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaDungeonPlacementActor> DungeonPlacementActor;
};
