#include "MetropiaBattleBoardMapActor.h"

#include "MetropiaBattleBoardPlayerPieceActor.h"
#include "MetropiaBattleBoardPlatformActor.h"

#include "MetropiaBattleBoardMapManagerActor.h"
#include "MetropiaBattleBoardMapNodeActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SplineMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "GameFramework/Pawn.h"

class AMetropiaBattleBoardMapManagerActor;

AMetropiaBattleBoardMapActor::AMetropiaBattleBoardMapActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	
	// 컴포넌트 배치
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
	
	springArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraSpringArm"));
	springArmComponent->SetupAttachment(RootComponent);
	
	cameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("MiniMapCamera"));
	cameraComponent->SetupAttachment(springArmComponent);
}

void AMetropiaBattleBoardMapActor::BeginPlay()
{
	Super::BeginPlay();	
}

void AMetropiaBattleBoardMapActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

/**
 * @brief SubwayMapManager를 찾아서 지하철 미니맵 엑터를 구성한다.
 * @details SubwayMapManager을 찾아서 엑터 배열의 위치를 참조해서 재구성함.
 *	1. 월드에서 SubwayMapManager 찾기
 *	2. 플랫폼 맵을 순회하면서 NodeActor 축소 배치
 */
void AMetropiaBattleBoardMapActor::GenerateMiniMap()
{
	if (!GetWorld())
	{
		return;
	}

	if (!NodeActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaBattleBoardMapActor::GenerateMiniMap : NodeActorClass is not set."));
		return;
	}

	AMetropiaDungeonGameState* gs = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!gs)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapActor::GenerateMiniMap : GameState is not MetropiaDungeonGameState"));
		return;
	}
	
	AMetropiaBattleBoardMapManagerActor* subwayMapManager = gs->GetBattleBoardMapManager();	
	if (!subwayMapManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaBattleBoardMapActor::GenerateMiniMap : subwayMapManager not found."));
		return;
	}
	
	GenerateNodeActors(subwayMapManager);
	GenerateMeshSpline(subwayMapManager);
	
}

/**
 * @brief 노드 엑터와 피스 엑터를 모두 비활성화한다.
 * @details 피스 엑터는 PlayerArray를 통해 PlayerState를 찾아서 비활성화한다.
 */
void AMetropiaBattleBoardMapActor::HiddenMap(bool isHidden)
{
	if (NodeActors.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("NodeActors not set."));
		return;
	}

	// 노드 비활성화
	for (AMetropiaBattleBoardMapNodeActor* element : NodeActors)
	{
		if (!IsValid(element))
		{
			continue;
		}
		
		element->SetActorHiddenInGame(isHidden);
		UPrimitiveComponent* Collider = element->GetComponentByClass<UPrimitiveComponent>();

		if (!IsValid(Collider))
		{
			continue;
		}

		Collider->SetCollisionProfileName(
			isHidden
				? FName(TEXT("NoCollision"))
				: FName(TEXT("MapNode")),
			true // bUpdateOverlaps
		);
	}

	for (const TPair<TObjectPtr<AMetropiaDungeonPlayerState>, TObjectPtr<AMetropiaBattleBoardPlayerPieceActor>>& Pair : PlayerPieces)
	{
		AMetropiaBattleBoardPlayerPieceActor* PieceActor = Pair.Value.Get();
		if (!IsValid(PieceActor))
		{
			continue;
		}
		
		PieceActor->SetActorHiddenInGame(isHidden);
	}
	
	this->SetActorHiddenInGame(isHidden);
	
	if (!isHidden)
	{	// 맵을 열 때 플레이어 위치를 갱신한다.
		SetPlayerPieceToCurrentPosition();
	}
}

bool AMetropiaBattleBoardMapActor::TryAddPlayerPiece(AMetropiaDungeonPlayerState* ps)
{
	if (!IsValid(ps) || !GetWorld() || !PlayerPieceActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece failed. PlayerState=%s, World=%s, PlayerPieceActorClass=%s"),
			IsValid(ps) ? *ps->GetName() : TEXT("Invalid"),
			GetWorld() ? TEXT("Valid") : TEXT("Invalid"),
			PlayerPieceActorClass ? TEXT("Valid") : TEXT("Invalid"));
		return false;
	}

	if (TObjectPtr<AMetropiaBattleBoardPlayerPieceActor>* ExistingPiece = PlayerPieces.Find(ps))
	{
		if (IsValid(ExistingPiece->Get()))
		{
			return MovePlayerPieceToCurrentLocation(ps);
		}

		PlayerPieces.Remove(ps);
	}

	// 피스 엑터 스폰 시작
	AMetropiaBattleBoardPlayerPieceActor* SpawnedPiece = GetWorld()->SpawnActor<AMetropiaBattleBoardPlayerPieceActor>(
		PlayerPieceActorClass,
		GetActorLocation(),
		FRotator::ZeroRotator);

	if (!IsValid(SpawnedPiece))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece failed. SpawnActor returned invalid piece. PlayerState=%s"),
			*ps->GetName());
		return false;
	}

	SpawnedPiece->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	SpawnedPiece->SetActorScale3D(FVector(NodeActorScale));
	SpawnedPiece->SetActorHiddenInGame(IsHidden());
	SpawnedPiece->OwnerPlayerState = ps;
	PlayerPieces.Add(ps, SpawnedPiece);
	const bool bMoved = MovePlayerPieceToCurrentLocation(ps);
	if (!bMoved)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece failed. Piece spawned but current node was not found. PlayerState=%s"),
			*ps->GetName());
		return false;
	}

	UE_LOG(LogTemp, Display, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece succeeded. PlayerState=%s, Piece=%s"),
		*ps->GetName(),
		*SpawnedPiece->GetName());

	return true;
}

UCameraComponent* AMetropiaBattleBoardMapActor::GetCameraComponent()
{
	return cameraComponent;
}

bool AMetropiaBattleBoardMapActor::MovePlayerPieceToCurrentLocation(AMetropiaDungeonPlayerState* PlayerState)
{
	if (!IsValid(PlayerState))
	{
		return false;
	}
	
	FSubwayLocationData LocationData = PlayerState->GetCurrentLocationData();	
	return MovePlayerPieceToNode(PlayerState, FindNodeByPlatform(LocationData.nodeActor));
}

bool AMetropiaBattleBoardMapActor::MovePlayerPieceToNode(AMetropiaDungeonPlayerState* PlayerState,
	AMetropiaBattleBoardMapNodeActor* NodeActor)
{
	if (!IsValid(PlayerState) || !IsValid(NodeActor))
	{
		return false;
	}
	
	TObjectPtr<AMetropiaBattleBoardPlayerPieceActor>* PiecePtr = PlayerPieces.Find(PlayerState);
	AMetropiaBattleBoardPlayerPieceActor* PieceActor = PiecePtr ? PiecePtr->Get() : nullptr;
	if (!IsValid(PieceActor))
	{
		return false;
	}
	
	PieceActor->OwnerPlayerState = PlayerState;
	PieceActor->SetActorLocation(NodeActor->GetActorLocation());
	return true;
}

bool AMetropiaBattleBoardMapActor::MovePlayerPieceToAreaName(AMetropiaDungeonPlayerState* PlayerState,
	const FString& AreaName)
{
	return MovePlayerPieceToNode(PlayerState, FindNodeByAreaName(AreaName));
}

AMetropiaBattleBoardMapNodeActor* AMetropiaBattleBoardMapActor::FindNodeByPlatform(
	AMetropiaBattleBoardPlatformActor* PlatformActor) const
{
	if (!IsValid(PlatformActor))
	{
		return nullptr;
	}
	
	for (AMetropiaBattleBoardMapNodeActor* NodeActor : NodeActors)
	{
		if (!IsValid(NodeActor))
		{
			continue;
		}
		
		if (NodeActor->GetPlatformActor() == PlatformActor)
		{
			return NodeActor;
		}
	}
	
	return nullptr;
}

AMetropiaBattleBoardMapNodeActor* AMetropiaBattleBoardMapActor::FindNodeByAreaName(const FString& AreaName) const
{
	if (AreaName.IsEmpty())
	{
		return nullptr;
	}
	
	for (AMetropiaBattleBoardMapNodeActor* NodeActor : NodeActors)
	{
		if (!IsValid(NodeActor))
		{
			continue;
		}
		
		AMetropiaBattleBoardPlatformActor* PlatformActor = NodeActor->GetPlatformActor();
		if (!IsValid(PlatformActor))
		{
			continue;
		}
		
		if (PlatformActor->GetNodeData().AreaName == AreaName)
		{
			return NodeActor;
		}
	}
	
	return nullptr;
}

/**
 * @brief 모든 노드를 순회하면서 가장 가까운 노드를 구하고 벡터 투영으로 진행도 계산해서 위치 갱신
 * @author 이성호
 */
void AMetropiaBattleBoardMapActor::SetPlayerPieceToCurrentPosition()
{
	if (NodeActors.IsEmpty())
	{
		return;
	}

	for (const TPair<TObjectPtr<AMetropiaDungeonPlayerState>, TObjectPtr<AMetropiaBattleBoardPlayerPieceActor>>& Pair : PlayerPieces)
	{
		AMetropiaDungeonPlayerState* PS = Pair.Key.Get();
		AMetropiaBattleBoardPlayerPieceActor* Piece = Pair.Value.Get();

		if (!IsValid(PS) || !IsValid(Piece))
		{
			continue;
		}

		APawn* PlayerPawn = PS->GetPawn();
		if (!IsValid(PlayerPawn))
		{
			continue;
		}

		FVector PawnLoc = PlayerPawn->GetActorLocation();

		// 1단계: 가장 가까운 플랫폼(Node) 찾기
		AMetropiaBattleBoardMapNodeActor* ClosestNodeActor = nullptr;
		float MinDistSq = UE_BIG_NUMBER;

		for (AMetropiaBattleBoardMapNodeActor* NodeActor : NodeActors)
		{
			if (IsValid(NodeActor) && IsValid(NodeActor->GetPlatformActor()))
			{
				AMetropiaBattleBoardPlatformActor* PlatformActor = NodeActor->GetPlatformActor();
				const FVector PlatformPlacementLocation = PlatformActor->GetWorldPlacementLocation();
				float DistSq = FVector::DistSquared(PawnLoc, PlatformPlacementLocation);
				if (DistSq < MinDistSq)
				{
					MinDistSq = DistSq;
					ClosestNodeActor = NodeActor;
				}
			}
		}

		if (!IsValid(ClosestNodeActor))
		{
			continue;
		}

		AMetropiaBattleBoardPlatformActor* ClosestPlatform = ClosestNodeActor->GetPlatformActor();
		
		// 2단계: ClosestPlatform과 연결된 복도 중 가장 가까운 선분(Segment) 찾기
		AMetropiaBattleBoardMapNodeActor* BestConnectedNode = nullptr;
		float BestSegmentDistSq = MinDistSq; // 기본값은 현재 플랫폼 중심과의 거리
		float BestProgress = 0.0f;

		for (const TObjectPtr<AMetropiaBattleBoardPlatformActor>& ConnectedPlatformPtr : ClosestPlatform->ConnectedPlatformActors)
		{
			AMetropiaBattleBoardPlatformActor* ConnectedPlatform = ConnectedPlatformPtr.Get();
			if (!IsValid(ConnectedPlatform))
			{
				continue;
			}

			AMetropiaBattleBoardMapNodeActor* ConnectedNodeActor = FindNodeByPlatform(ConnectedPlatform);
			if (!IsValid(ConnectedNodeActor))
			{
				continue;
			}

			FVector A = ClosestPlatform->GetWorldPlacementLocation();
			FVector B = ConnectedPlatform->GetWorldPlacementLocation();

			// 선분 AB에서 PawnLoc와 가장 가까운 점 찾기
			FVector ClosestPointOnSegment = FMath::ClosestPointOnSegment(PawnLoc, A, B);
			float SegmentDistSq = FVector::DistSquared(PawnLoc, ClosestPointOnSegment);

			// 플레이어가 복도(선분) 위에 있다면 (또는 기존 Best보다 더 가깝다면) 갱신
			if (SegmentDistSq < BestSegmentDistSq)
			{
				BestSegmentDistSq = SegmentDistSq;
				BestConnectedNode = ConnectedNodeActor;

				FVector AB = B - A;
				FVector AP = PawnLoc - A;
				float DotAB = FVector::DotProduct(AB, AB);
				if (DotAB > KINDA_SMALL_NUMBER)
				{
					BestProgress = FVector::DotProduct(AP, AB) / DotAB;
					BestProgress = FMath::Clamp(BestProgress, 0.0f, 1.0f);
				}
			}
		}

		// 3단계: 미니맵 위치 결정 및 반영
		FVector MapNodeA = ClosestNodeActor->GetActorLocation();
		FVector TargetPieceLocation = MapNodeA;

		if (IsValid(BestConnectedNode))
		{
			FVector MapNodeB = BestConnectedNode->GetActorLocation();
			TargetPieceLocation = FMath::Lerp(MapNodeA, MapNodeB, BestProgress);
		}
		
		Piece->SetActorLocation(TargetPieceLocation);
	}
}

/**
 * @brief 월드에 배치된 노드 맵을 MiniMapScale만큼 비율로 모방하여 만드는 함수
 * @param mapManager 사용하는 BattleBoardMapManager 클래스
 * @details BattleBoardMapManager를 통해 수집한 노드 맵 엑터를 찾아서 월드와 동일하게 엑터를 생성한다.
 */
void AMetropiaBattleBoardMapActor::GenerateNodeActors(AMetropiaBattleBoardMapManagerActor* mapManager)
{
	const FVector MiniMapOrigin = GetActorLocation();
	const FVector MapWorldOrigin = mapManager->GetActorLocation();
	
	FBox MiniMapLocalBounds(ForceInit);
	
	const TMap<EStationLineType, FStationPlatformArray>& PlatformMap = mapManager->GetPlatformMap();
	for (const TPair<EStationLineType, FStationPlatformArray>& Pair : PlatformMap)
	{
		const FStationPlatformArray& PlatformArray = Pair.Value;
	
		for (AMetropiaBattleBoardPlatformActor* PlatformActor : PlatformArray.Platforms)
		{
			if (!IsValid(PlatformActor))
			{
				continue;
			}
	
			const FVector PlatformLayoutLocation = PlatformActor->GetMapLayoutLocation();
			const FVector RelativeWorldLocation = PlatformLayoutLocation - MapWorldOrigin;
	
			const FVector MiniMapLocalLocation(
				RelativeWorldLocation.X * MiniMapScale,
				RelativeWorldLocation.Y * MiniMapScale,
				NodeLocalZOffset
			);

			const FVector MiniMapWorldLocation =
				GetActorTransform().TransformPosition(MiniMapLocalLocation)
				+ FVector(0.f, 0.f, NodeSpawnWorldZOffset);
			
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
	
			AMetropiaBattleBoardMapNodeActor* SpawnedNode =
				GetWorld()->SpawnActor<AMetropiaBattleBoardMapNodeActor>(
					NodeActorClass,
					MiniMapWorldLocation,
					GetActorRotation(),
					SpawnParams
				);
	
			if (IsValid(SpawnedNode))
			{
				SpawnedNode->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
				
				SpawnedNode->SetActorRelativeLocation(MiniMapLocalLocation);
				
				SpawnedNode->SetActorScale3D(FVector(NodeActorScale));
				SpawnedNode->SetPlatformActor(PlatformActor);
				SpawnedNode->SetMapNameText(FText::FromString(PlatformActor->GetNodeData().AreaName));
				PlatformActor->SetMiniMapNodeActor(SpawnedNode);
	
				if (UPrimitiveComponent* PrimitiveComp =
					Cast<UPrimitiveComponent>(SpawnedNode->GetRootComponent()))
				{
					PrimitiveComp->SetCollisionProfileName(TEXT("MapNode"));
				}
	
				NodeActors.Add(SpawnedNode);
				MiniMapLocalBounds += MiniMapLocalLocation;
			}
		}
	}
	
	if (IsValid(springArmComponent) && MiniMapLocalBounds.IsValid)
	{
		const FVector Center = MiniMapLocalBounds.GetCenter();
		springArmComponent->SetRelativeLocation(
			FVector(Center.X, Center.Y + CameraArmYOffset, springArmComponent->GetRelativeLocation().Z)
		);
	}
}

/**
 * @brief 노드 사이에 Spline Mesh Component를 만드는 함수
 * @authors 이성호
 * @details 시작과 끝 노드 위치를 이용해 Spline Mesh Component를 구성하는 함수로 
 *			미니맵 생성할 때 같이 생성한다.
 *			컴포넌트는 MetropiaBattleboardMapActor에 추가된다.
 */
void AMetropiaBattleBoardMapActor::GenerateMeshSpline(AMetropiaBattleBoardMapManagerActor* mapManager)
{
	if (!mapManager)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapActor::GenerateMeshSpline mapManager is nullptr"));
		return;
	}

	if (NodeActors.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaBattleBoardMapActor::GenerateMeshSpline NodeActors is empty"));
		return;
	}

	TMap<AMetropiaBattleBoardPlatformActor*, AMetropiaBattleBoardMapNodeActor*> PlatformNodeMap; // 사용가능한 플랫폼 엑터 수집
	for (AMetropiaBattleBoardMapNodeActor* NodeActor : NodeActors)
	{
		if (!IsValid(NodeActor))
		{
			continue;
		}

		AMetropiaBattleBoardPlatformActor* PlatformActor = NodeActor->GetPlatformActor();
		if (!IsValid(PlatformActor))
		{
			continue;
		}

		PlatformNodeMap.Add(PlatformActor, NodeActor);
	}

	TSet<FString> CreatedConnectionKeys; // 중복 여부를 확인하기 위한 set
	for (const TPair<AMetropiaBattleBoardPlatformActor*, AMetropiaBattleBoardMapNodeActor*>& Pair : PlatformNodeMap)
	{
		AMetropiaBattleBoardPlatformActor* PlatformActor = Pair.Key;
		AMetropiaBattleBoardMapNodeActor* NodeActor = Pair.Value;
		if (!IsValid(PlatformActor) || !IsValid(NodeActor))
		{
			continue;
		}
		
		// 연결된 엑터 탐색해서 추가하기
		for (const TObjectPtr<AMetropiaBattleBoardPlatformActor>& ConnectedPlatformActor : PlatformActor->ConnectedPlatformActors)
		{
			if (!IsValid(ConnectedPlatformActor))
			{
				continue;
			}

			AMetropiaBattleBoardMapNodeActor* const* ConnectedNodeActorPtr = PlatformNodeMap.Find(ConnectedPlatformActor.Get());
			if (!ConnectedNodeActorPtr || !IsValid(*ConnectedNodeActorPtr))
			{
				continue;
			}

			AMetropiaBattleBoardMapNodeActor* ConnectedNodeActor = *ConnectedNodeActorPtr;
			const uint32 StartPlatformId = PlatformActor->GetUniqueID();
			const uint32 EndPlatformId = ConnectedPlatformActor->GetUniqueID();
			const FString ConnectionKey = StartPlatformId < EndPlatformId
				? FString::Printf(TEXT("%u_%u"), StartPlatformId, EndPlatformId)
				: FString::Printf(TEXT("%u_%u"), EndPlatformId, StartPlatformId);
			if (CreatedConnectionKeys.Contains(ConnectionKey))
			{
				continue;
			}
			CreatedConnectionKeys.Add(ConnectionKey);

			const FVector StartLocation = GetActorTransform().InverseTransformPosition(NodeActor->GetActorLocation());
			const FVector EndLocation = GetActorTransform().InverseTransformPosition(ConnectedNodeActor->GetActorLocation());
			const FVector SplineTangent = EndLocation - StartLocation;
			if (SplineTangent.IsNearlyZero())
			{
				continue;
			}

			USplineMeshComponent* SplineMeshComponent = NewObject<USplineMeshComponent>(this);
			if (!IsValid(SplineMeshComponent))
			{
				continue;
			}

			SplineMeshComponent->SetMobility(EComponentMobility::Movable);
			SplineMeshComponent->SetupAttachment(RootComponent);
			SplineMeshComponent->SetStaticMesh(SplineStaticMesh);
			SplineMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SplineMeshComponent->SetStartAndEnd(StartLocation, SplineTangent, EndLocation, SplineTangent);
			SplineMeshComponent->SetHiddenInGame(IsHidden());
			SplineMeshComponent->SetStartScale({SplineMeshScale, SplineMeshScale});
			SplineMeshComponent->SetEndScale({SplineMeshScale, SplineMeshScale});
			AddInstanceComponent(SplineMeshComponent);
			SplineMeshComponent->RegisterComponent();

			SplineMeshComponents.Add(SplineMeshComponent);
		}
	}	
}
