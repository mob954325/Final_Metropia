#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MetropiaBattleBoardMapComponent.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class AMetropiaDungeonPlayerState;
class AMetropiaBattleBoardMapNodeActor;
class UFloatingPawnMovement;
class UCameraComponent;
class USpringArmComponent;
class AMainBoardSubwayMapActor;
class AMetropiaBattleBoardMapActor;

/**
 * @class 던전 레벨의 맵 관련 기능을 담당하는 클래스
 * @authors 이성호
 * @brief 미니맵 열기, 피스 엑터 스폰 등 함수가 있음.
 */
UCLASS()
class METROPIA_API UMetropiaBattleBoardMapComponent : public UActorComponent 
{
	GENERATED_BODY()

public:		
	UMetropiaBattleBoardMapComponent();	
	
	// 스폰할 보드 엑터
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Board")
	TSubclassOf<AMetropiaBattleBoardMapActor> BattleBoardMapActorClass;
	
	// 생성된 보드 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board")
	TObjectPtr<AMetropiaBattleBoardMapActor> BattleBoardMapActorInstance;	
	
	// SubwayMiniActorInstance hidden상태를 체크하고 반대로 활성화
	UFUNCTION()
	void SetMiniMapHiddenToggle();
	
	// SubwayMiniActorInstance hidden 상태 변경 함수
	UFUNCTION()
	void SetMiniMapHidden(bool hidden);
	
	// 맵을 누를 때 : 서버에게 이동하겠다고 알리는 함수
	UFUNCTION(Server, Reliable)
	void RequestServerToMoveMap(AMetropiaDungeonPlayerState* data, AMetropiaBattleBoardMapNodeActor* nodeActor);
	
	// 맵 엑터 스폰 함수
	void EnsureLocalMiniMapReady(APawn* playerPawn);
	
	// 맵 카메라로 전환하는 함수
	UFUNCTION(Client, Reliable)
	void ToggleViewTargetToMapCamera(APlayerController* pc);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Board")
	float MiniMapSpawnHeight = 1000.f;
	
private:
	// 지하철 맵 엑터 스폰 함수
	void SpawnMiniMapActor();
	
	// 피스 엑터 스폰 시도 함수
	bool TryAddPlayerPieceToMiniMap();
	
	// 맵 피스 등록 여부
	bool bMiniMapPieceAdded = false;
	
	// GS에 ps등록, 제거 이벤트 등록 함수
	void BindGameStateDelegates();
	void BindPlayerStateLocationDelegates();
	void BindPlayerStateLocationDelegate(AMetropiaDungeonPlayerState* PlayerState);
		
	UFUNCTION()
	void HandlePlayerStateAdded(APlayerState* addedPlayerState);

	UFUNCTION()
	void HandlePlayerStateRemoved(APlayerState* removedPlayerState);
	
	UFUNCTION()
	void HandlePlayerCurrentLocationChanged(AMetropiaDungeonPlayerState* PlayerState);
};
