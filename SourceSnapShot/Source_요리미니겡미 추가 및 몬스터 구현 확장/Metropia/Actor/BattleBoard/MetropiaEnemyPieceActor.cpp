#include "MetropiaEnemyPieceActor.h"

#include "MetropiaBattleBoardMapNodeActor.h"
#include "MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"

AMetropiaEnemyPieceActor::AMetropiaEnemyPieceActor()
{
	PrimaryActorTick.bCanEverTick = false;	
}

void AMetropiaEnemyPieceActor::BeginPlay()
{
	Super::BeginPlay();	
}

void AMetropiaEnemyPieceActor::SetLocationByData(const FSubwayLocationData& data)
{
	if (!data.nodeActor)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaEnemyPieceActor::SetLocationByData: dataNodeActor is NULL"));
		return;
	}
	
	AMetropiaBattleBoardMapNodeActor* MiniNodeActor = data.nodeActor->GetMiniMapNodeActor();	
	if (!MiniNodeActor)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaEnemyPieceActor::SetLocationByData : MiniNodeActor is nullptr"));
		return;
	}
	
	SetActorLocation(MiniNodeActor->GetActorLocation());
}