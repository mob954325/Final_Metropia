#include "MetropiaBattleBoardPlayerPieceActor.h"
#include "MetropiaBattleBoardPlatformActor.h"
#include "MetropiaBattleBoardMapNodeActor.h"

AMetropiaBattleBoardPlayerPieceActor::AMetropiaBattleBoardPlayerPieceActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}

void AMetropiaBattleBoardPlayerPieceActor::BeginPlay()
{
	Super::BeginPlay();
}

/**
 * @class 위치 초기화 함수
 * @details 현재 위치 데이터를 엑터를 이동시키는 함수
 */
void AMetropiaBattleBoardPlayerPieceActor::SetLocationByData(AMetropiaDungeonPlayerState* ps)
{
	OwnerPlayerState = ps;
	
	FSubwayLocationData data =	ps->GetCurrentLocationData();
	AMetropiaBattleBoardPlatformActor* platformActor = data.nodeActor;
	if (!platformActor)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerPieceActor::SetLocationByData : platformActor is nullptr"));
		return;
	}	
	
	AMetropiaBattleBoardMapNodeActor* MiniNodeActor = platformActor->GetMiniMapNodeActor();	
	if (!MiniNodeActor)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaPlayerPieceActor::SetLocationByData : MiniNodeActor is nullptr"));
		return;
	}
	
	this->SetActorLocation(MiniNodeActor->GetActorLocation());
}
