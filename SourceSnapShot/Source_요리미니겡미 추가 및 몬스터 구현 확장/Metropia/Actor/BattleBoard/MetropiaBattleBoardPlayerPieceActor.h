#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "MetropiaBattleBoardPlayerPieceActor.generated.h"

class AMetropiaDungeonPlayerState;
class USubwayPlayerPieceComponent;
class UMetropiaBattleBoardInputComponent;
/**
 * @class 지하철 미니 맵에 플레이어를 표시할 엑터
 * @authors 이성호
 * @brief 본인을 조종하는 PlayerState가 저장되어 있다.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardPlayerPieceActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardPlayerPieceActor();

protected:
	virtual void BeginPlay() override;
	
public:
	void SetLocationByData(AMetropiaDungeonPlayerState* ps);
	
	// 이 엑터와 연관된 플레이어 상태
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece Data")	
	TObjectPtr<AMetropiaDungeonPlayerState> OwnerPlayerState;
};
