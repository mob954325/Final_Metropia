#include "MetropiaNoiseComponent.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Interface/MetropiaNoiseReceiverInterface.h"

UMetropiaNoiseComponent::UMetropiaNoiseComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaNoiseComponent::BeginPlay()
{
	Super::BeginPlay();
	
	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (gs)
	{
		cachedMapManagerActor = gs->GetBattleBoardMapManager();
	}
}

/**
 * @brief 소읍 타입에 따라서 정해진 범위 만큼 이벤트 함수 호출
 * @param noiseType 소음 타입
 * @param currentLocationData 소음 발생 위치 데이터 
 * @details 범위만큼 노드에 점유하고 있는 캐릭터의 UMetropiaNoiseReceiverInterface의 OnNoiseDetected 함수를 호출합니다.
 */
void UMetropiaNoiseComponent::EmitNoise(ENoiseType noiseType, const FSubwayLocationData& currentLocationData)
{
	int noiseRange = GetNoiseRange(noiseType);
	
	TArray<AMetropiaBattleBoardPlatformActor*> platforms = cachedMapManagerActor->GetPlatformsInRange(currentLocationData, noiseRange);
	
	TArray<AActor*> actors;
	
	for (AMetropiaBattleBoardPlatformActor* platform : platforms)
	{
		if (!IsValid(platform))
		{
			continue;
		}
		
		for (AActor* occupant : platform->GetOccupants())
		{
			actors.Add(occupant);
		}
	}
	
	for (AActor* occupant : actors)
	{
		if (GetOwner() && occupant == GetOwner()) continue; // 자기자신 무시
		
		if (!IsValid(occupant) || !occupant->Implements<UMetropiaNoiseReceiverInterface>())
		{
			continue;
		}
		
		IMetropiaNoiseReceiverInterface::Execute_OnNoiseDetected(occupant, noiseType, currentLocationData);
	}
}

int UMetropiaNoiseComponent::GetNoiseRange(ENoiseType type) const
{
	switch (type)
	{
	case ENoiseType::Move:
		return MoveNoiseRange;
	case ENoiseType::Craft:
		return CraftNoiseRange;
	case ENoiseType::GunShot:
		return UseFirearmNoiseRange;
	case ENoiseType::VaultOpen:
		return OpenVaultNoiseRange;
	case ENoiseType::Battle:
		return CombatNoiseRange;
	}
	
	return 0;
}
