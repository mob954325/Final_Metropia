#include "MetropiaBoardSpawnComponent.h"

#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardNodeData.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Components/BattleBoard/MetropiaBoardGraphComponent.h"

UMetropiaBoardSpawnComponent::UMetropiaBoardSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

/**
 * @brief 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
 * @details 플랫폼의 nodeData에서 Type이 EBN_SpawnPlayer이고 bIsAlreadySpawnPlayer 가 false인 위치만 수집 후 결정
 *			싱글 게임에서는 플레이어와 적을 bIsRivalSpawn 변수로 통해 구분해서 위치를 제공한다.
 * @param bIsRivalSpawn 라이벌 스폰 여부 ( 싱글 게임일 때 적 위치 )
 * @param OutType 랜덤 지정된 플랫폼 엑터의 지하철 선 타입
 * @param OutPlatform 지정된 플랫폼 엑터
 * @return 스폰할 위치
 */
FVector UMetropiaBoardSpawnComponent::GetRandomSpawnLocation(
	UMetropiaBoardGraphComponent* GraphComponent,
	bool bIsRivalSpawn,
	EStationLineType& OutType,
	AMetropiaBattleBoardPlatformActor*& OutPlatform)
{
	OutPlatform = nullptr;

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardSpawnComponent::GetRandomSpawnLocation GraphComponent is nullptr"));

		if (AActor* OwnerActor = GetOwner())
		{
			return OwnerActor->GetActorLocation();
		}

		return FVector::ZeroVector;
	}

	const EBoardNodeType TargetSpawnNodeType = bIsRivalSpawn
		? EBoardNodeType::EBN_SpawnRival
		: EBoardNodeType::EBN_SpawnPlayer;

	struct FSpawnCandidate
	{
		EStationLineType LineType;
		AMetropiaBattleBoardPlatformActor* Platform = nullptr;
	};

	TArray<FSpawnCandidate> SpawnCandidates;
	const TMap<EStationLineType, FStationPlatformArray>& PlatformMap = GraphComponent->GetPlatformMap();

	// 스폰 가능한 플랫폼만 수집
	for (const TPair<EStationLineType, FStationPlatformArray>& Pair : PlatformMap)
	{
		const EStationLineType LineType = Pair.Key;
		const FStationPlatformArray& PlatformArray = Pair.Value;

		for (AMetropiaBattleBoardPlatformActor* PlatformActor : PlatformArray.Platforms)
		{
			if (!IsValid(PlatformActor))
			{
				continue;
			}

			const FMetropiaBattleBoardNodeData& NodeData = PlatformActor->GetNodeData();

			if (NodeData.NodeType != TargetSpawnNodeType)
			{
				continue;
			}

			if (NodeData.bIsAlreadySpawnPlayer)
			{
				continue;
			}

			SpawnCandidates.Add({ LineType, PlatformActor });
		}
	}

	// 수집된 후보 중 랜덤 선택
	if (SpawnCandidates.Num() > 0)
	{
		const int32 RandomIndex = FMath::RandRange(0, SpawnCandidates.Num() - 1);
		const FSpawnCandidate& SelectedCandidate = SpawnCandidates[RandomIndex];

		OutType = SelectedCandidate.LineType;
		OutPlatform = SelectedCandidate.Platform;

		FVector ResultLocation = OutPlatform->GetSpawnLocation();
		
		// 스폰 여부 갱신
		FMetropiaBattleBoardNodeData NodeData = OutPlatform->GetNodeData();
		NodeData.bIsAlreadySpawnPlayer = true;
		OutPlatform->SetNodeData(NodeData);		
		
		return ResultLocation;
	}

	// 스폰 가능한 플랫폼이 없으면, 존재하는 첫 번째 유효 플랫폼 위치 반환
	for (const TPair<EStationLineType, FStationPlatformArray>& Pair : PlatformMap)
	{
		const EStationLineType LineType = Pair.Key;
		const FStationPlatformArray& PlatformArray = Pair.Value;

		for (AMetropiaBattleBoardPlatformActor* PlatformActor : PlatformArray.Platforms)
		{
			if (!IsValid(PlatformActor))
			{
				continue;
			}

			OutType = LineType;
			OutPlatform = PlatformActor;

			return PlatformActor->GetSpawnLocation();
		}
	}

	if (AActor* OwnerActor = GetOwner())
	{
		return OwnerActor->GetActorLocation();
	}

	return FVector::ZeroVector;
}
