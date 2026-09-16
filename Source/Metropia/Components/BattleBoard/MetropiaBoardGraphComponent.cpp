#include "MetropiaBoardGraphComponent.h"

#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"

UMetropiaBoardGraphComponent::UMetropiaBoardGraphComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const TMap<EStationLineType, FStationPlatformArray>& UMetropiaBoardGraphComponent::GetPlatformMap() const
{
	return PlatformMap;
}

/**
 * @brief 플랫폼 수집 함수
 * @authors 이성호
 */
void UMetropiaBoardGraphComponent::EnsureInitialized()
{
	if (bEnsureInitialized)
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(),
		AMetropiaBattleBoardPlatformActor::StaticClass(),
		FoundActors
	);

	for (AActor* Actor : FoundActors)
	{
		AMetropiaBattleBoardPlatformActor* Platform = Cast<AMetropiaBattleBoardPlatformActor>(Actor);
		RegisterPlatform(Platform);
	}
	
	bEnsureInitialized = true;
}

/**
 * @brief 시작점 데이터와 도착점 데이터를 통해 도착점으로 이동할 수 있는지 확인하는 함수
 * @authors 이성호
 * @param StartData 시작 위치 
 * @param DestinationData 도착 위치
 * @param MoveCount 이동할 수 있는 횟수 
 * @return 시작 위치에서 도착 위치까지 길이 연결되어 있고 횟수 안에 이동할 수 있는지 여부
 * @details StartData에 DestinationData의 엑터가 연결되어있는지 확인하고 없으면 false를 반환하여 무시한다.
 *			260601 : MoveCount는 현재 무시되며 모든 이동은 인접한 노드만 할 수 있게 처리한다.
 */
bool UMetropiaBoardGraphComponent::CheckCanReachToDestination(
	const FSubwayLocationData& StartData,
	const FSubwayLocationData& DestinationData,
	int32 /*MoveCount*/) const
{
	for (AMetropiaBattleBoardPlatformActor* Platform : StartData.nodeActor->ConnectedPlatformActors)
	{
		if (Platform == DestinationData.nodeActor)
		{
			return true;
		}
	}
	
	return false;
}

/**
 * @brief BFS 탐색으로 range 범위의 노드를 찾는 함수
 * @authors 이성호
 */
TArray<AMetropiaBattleBoardPlatformActor*> UMetropiaBoardGraphComponent::GetPlatformsInRange(
	const FSubwayLocationData& CurrentLocationData,
	int32 Range) const
{
	TArray<AMetropiaBattleBoardPlatformActor*> Result;
	
	if (Range < 0)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardGraphComponent::GetPlatformsInRange : Range is negative"));		
		return Result;
	}
	
	if (!IsValid(CurrentLocationData.nodeActor))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardGraphComponent::GetPlatformsInRange : CurrentLocationData's node actor is nullptr"));
		return Result;
	}
	
	TQueue<TPair<AMetropiaBattleBoardPlatformActor*, int32>> Queue; // 플랫폼, 매개변수 위치로부터 거리
	TSet<AMetropiaBattleBoardPlatformActor*> Visited;
	
	Queue.Enqueue({CurrentLocationData.nodeActor, 0});
	Visited.Add(CurrentLocationData.nodeActor);
	
	while (!Queue.IsEmpty())
	{
		TPair<AMetropiaBattleBoardPlatformActor*, int32> CurrentPair = { nullptr, -1 };
		if (!Queue.Dequeue(CurrentPair))
		{
			break;
		}
		
		AMetropiaBattleBoardPlatformActor* CurrentPlatform = CurrentPair.Key;
		const int32 CurrentRange = CurrentPair.Value;
		
		if (!IsValid(CurrentPlatform))
		{
			continue;
		}
		
		// 범위 내면 반환할 플랫홈 추가
		Result.Add(CurrentPlatform);

		if (CurrentRange >= Range)
		{
			continue; // 얻을 범위까지 도달하면 탐색하지 말고 다음 요소 검사
		}
		
		// 연결된 엑터 탐색
		for (AMetropiaBattleBoardPlatformActor* ConnectedPlatform : CurrentPlatform->ConnectedPlatformActors)
		{
			if (!IsValid(ConnectedPlatform))
			{
				continue;
			}
			
			if (Visited.Contains(ConnectedPlatform))
			{
				continue;
			}
			
			Visited.Add(ConnectedPlatform);
			Queue.Enqueue(TPair<AMetropiaBattleBoardPlatformActor*, int32>(ConnectedPlatform, CurrentRange + 1));
		}
	}
	
	return Result;
}

bool UMetropiaBoardGraphComponent::FindPathBFS(
	const FSubwayLocationData& StartLocationData,
	const FSubwayLocationData& EndLocationData,
	TArray<FSubwayLocationData>& OutPath) const
{
	OutPath.Empty();
	
	AMetropiaBattleBoardPlatformActor* StartNode = StartLocationData.nodeActor;
	AMetropiaBattleBoardPlatformActor* EndNode = EndLocationData.nodeActor;

	if (!IsValid(StartNode) || !IsValid(EndNode))
	{
		return false;
	}

	if (StartNode == EndNode)
	{
		OutPath.Add(StartLocationData);
		return true;
	}

	// 탐색할 노드 대기열
	TQueue<AMetropiaBattleBoardPlatformActor*> Queue;

	// 이미 방문한 노드
	TSet<AMetropiaBattleBoardPlatformActor*> VisitedNodes;

	// 각 노드가 어디서 왔는지 저장
	TMap<AMetropiaBattleBoardPlatformActor*, AMetropiaBattleBoardPlatformActor*> ParentMap;

	Queue.Enqueue(StartNode);
	VisitedNodes.Add(StartNode);
	ParentMap.Add(StartNode, nullptr);

	while (!Queue.IsEmpty())
	{
		AMetropiaBattleBoardPlatformActor* CurrentNode = nullptr;
		Queue.Dequeue(CurrentNode);

		if (!IsValid(CurrentNode))
		{
			continue;
		}

		if (CurrentNode == EndNode)
		{
			break;
		}

		for (AMetropiaBattleBoardPlatformActor* NextNode : CurrentNode->ConnectedPlatformActors)
		{
			if (!IsValid(NextNode))
			{
				continue;
			}

			if (VisitedNodes.Contains(NextNode))
			{
				continue;
			}

			VisitedNodes.Add(NextNode);
			ParentMap.Add(NextNode, CurrentNode);
			Queue.Enqueue(NextNode);
		}
	}

	// 목표 노드까지 도달하지 못함
	if (!VisitedNodes.Contains(EndNode))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBoardGraphComponent::FindPathBFS : Cant reached to goal node"));
		
		return false;
	}

	// EndNode에서 StartNode까지 부모를 따라가며 경로 복원
	AMetropiaBattleBoardPlatformActor* PathNode = EndNode;

	while (PathNode)
	{
		if (PathNode == StartNode)
		{
			break;
		}
		
		FSubwayLocationData PathLocationData;
		PathLocationData.lineType = PathNode->StationLineType;
		PathLocationData.nodeActor = PathNode;
		
		OutPath.Insert(PathLocationData, 0);

		PathNode = ParentMap.FindRef(PathNode);
	}

	return true;
}

AMetropiaBattleBoardPlatformActor* UMetropiaBoardGraphComponent::FindPlatform(
	EStationLineType LineType,
	FName AreaName) const
{
	const FStationPlatformArray* StationArray = PlatformMap.Find(LineType);
	if (!StationArray)
	{
		return nullptr;
	}

	for (AMetropiaBattleBoardPlatformActor* Platform : StationArray->Platforms)
	{
		if (IsValid(Platform) && Platform->GetNodeData().AreaName == AreaName)
		{
			return Platform;
		}
	}

	return nullptr;
}

void UMetropiaBoardGraphComponent::RegisterPlatform(AMetropiaBattleBoardPlatformActor* Platform)
{
	if (!IsValid(Platform))
	{
		return;
	}

	const EStationLineType Type = Platform->StationLineType;

	PlatformMap.FindOrAdd(Type).Platforms.Add(Platform);
}
