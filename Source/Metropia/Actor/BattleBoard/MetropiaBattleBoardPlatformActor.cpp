#include "MetropiaBattleBoardPlatformActor.h"
#include "MetropiaDungeonPlacementActor.h"

#include "MetropiaBattleBoardMapNodeActor.h"
#include "Components/ArrowComponent.h"
#include "DrawDebugHelpers.h"
#include "Net/UnrealNetwork.h"

AMetropiaBattleBoardPlatformActor::AMetropiaBattleBoardPlatformActor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// 에디터 뷰포트에서도 Tick이 돌 수 있도록 설정
	PrimaryActorTick.bStartWithTickEnabled = true;
	bReplicates = true;
	bAlwaysRelevant = true;
}

void AMetropiaBattleBoardPlatformActor::OnRep_NodeData()
{
	ApplyMiniNodeVisual();
}

const FMetropiaBattleBoardNodeData& AMetropiaBattleBoardPlatformActor::GetNodeData() const
{
	return NodeData;
}

void AMetropiaBattleBoardPlatformActor::SetNodeData(FMetropiaBattleBoardNodeData nodeData)
{
	if (!HasAuthority())
	{
		return;
	}
	
	NodeData = nodeData;
	ApplyMiniNodeVisual();
	ForceNetUpdate();
}

/**
 * @brief 스폰할 위치를 가져온다.
 * @author 이성호
 */
FVector AMetropiaBattleBoardPlatformActor::GetSpawnLocation() const
{
	if (IsValid(DungeonPlacementActor))
	{
		return DungeonPlacementActor->GetSpawnLocation();
	}

	UArrowComponent* Arrow = GetComponentByClass<UArrowComponent>();
	if (!Arrow)
	{
		FVector Location = GetActorLocation();
		Location.Z += 200.f;
		return Location;
	}

	FVector Location = Arrow->GetComponentLocation();
	Location.Z += 200.f;
	return Location;
}

void AMetropiaBattleBoardPlatformActor::BeginPlay()
{
	Super::BeginPlay();
	
}

void AMetropiaBattleBoardPlatformActor::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);	
	
	DOREPLIFETIME(ThisClass, PlatformStateFlags);
	DOREPLIFETIME(ThisClass, NodeData);
}

void AMetropiaBattleBoardPlatformActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	// 가독성을 위한 선 표시
#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld()) // PIE/게임 실행중일 때를 제외하고 뷰포트에서만 실행하기
	{
		DrawConnectedPlatforms(ConnectedPlatformActors, FColor::Green);
		DrawStationName(GetActorLocation(), FColor::White);

		if (IsValid(DungeonPlacementActor))
		{
			DrawStationName(DungeonPlacementActor->GetPlacementLocation(), FColor::Cyan);
		}
	}
#endif
}

void AMetropiaBattleBoardPlatformActor::SetMiniMapNodeActor(AMetropiaBattleBoardMapNodeActor* nodeActor)
{
	miniMapNodeActor = nodeActor;
	
	if (HasAuthority())
	{
		RefreshPlatformState_Server();
	}
	else
	{
		ApplyMiniNodeVisual();
	}
}

#if WITH_EDITOR
void AMetropiaBattleBoardPlatformActor::DrawStationName(const FVector& Location, FColor TextColor) const
{
	if (NodeData.AreaName.IsEmpty())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector TextLocation = Location + FVector(0.f, 0.f, 150.f);
	DrawDebugString(
		World,
		TextLocation,
		NodeData.AreaName,
		nullptr,
		TextColor,
		0.f,
		true,
		50.f
	);
}
#endif

AMetropiaBattleBoardMapNodeActor* AMetropiaBattleBoardPlatformActor::GetMiniMapNodeActor() const
{
	return miniMapNodeActor;
}

/**
 * @brief 지하철 표시하는 노드 위치
 * @author 이성호
 */
FVector AMetropiaBattleBoardPlatformActor::GetMapLayoutLocation() const
{
	return GetActorLocation();
}

/**
 * @brief 실제 해당 노드에 대응되는 월드 엑터 위치 반환
 * @author 이성호
 */
FVector AMetropiaBattleBoardPlatformActor::GetWorldPlacementLocation() const
{
	if (IsValid(DungeonPlacementActor))
	{
		return DungeonPlacementActor->GetPlacementLocation();
	}

	return GetActorLocation();
}

int32 AMetropiaBattleBoardPlatformActor::GetPlatformStateFlag() const
{
	return PlatformStateFlags;
}

void AMetropiaBattleBoardPlatformActor::SetPlatformStateFlag(EPlatformStateType stateType, bool bEnabled)
{
	const int32 FlagValue = static_cast<int32>(stateType);

	if (bEnabled)
	{
		PlatformStateFlags |= FlagValue;
	}
	else
	{
		PlatformStateFlags &= ~FlagValue;
	}
}

bool AMetropiaBattleBoardPlatformActor::HasPlatformStateFlag(EPlatformStateType stateType) const
{
	return EnumHasAnyFlags(static_cast<EPlatformStateType>(PlatformStateFlags), stateType);
}

/**
 * @brief 플랫폼 점유하는 액터 추가 함수
 * @authors 이성호
 */
void AMetropiaBattleBoardPlatformActor::AddOccupant(AActor* actor)
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (!IsValid(actor))
	{
		return;
	}
	
	occupants.AddUnique(actor);
	RefreshPlatformState_Server();
}

/**
 * @brief 플랫폼 점유하는 액터 제거 함수
 * @authors 이성호
 */
void AMetropiaBattleBoardPlatformActor::RemoveOccupant(AActor* actor)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!IsValid(actor))
	{
		return;
	}

	occupants.Remove(actor);
	RefreshPlatformState_Server();	
}

TArray<AActor*> AMetropiaBattleBoardPlatformActor::GetOccupants() const
{
	return occupants;
}

int32 AMetropiaBattleBoardPlatformActor::GetOccupantsCount() const
{
	return occupants.Num();
}

EBoardNodeType AMetropiaBattleBoardPlatformActor::GetNodeType() const
{
	return NodeData.NodeType;
}

void AMetropiaBattleBoardPlatformActor::SetActiveEscape(bool bIsActive)
{
	if (!HasAuthority())
	{
		return;
	}
	
	NodeData.bIsEscapable = bIsActive;
	ApplyMiniNodeVisual();
	ForceNetUpdate();
}

bool AMetropiaBattleBoardPlatformActor::IsActiveEscapable() const
{
	return NodeData.bIsEscapable;
}

#if WITH_EDITOR
bool AMetropiaBattleBoardPlatformActor::ShouldTickIfViewportsOnly() const
{
	return true;
}
#endif

void AMetropiaBattleBoardPlatformActor::OnRep_PlatformStateFlag()
{
	ApplyMiniNodeVisual();
}

void AMetropiaBattleBoardPlatformActor::RefreshPlatformState_Server()
{
	if (!HasAuthority())
	{
		return;
	}
	
	// 2명이면 상태 Lock 추가
	if (occupants.Num() >= 2)
	{
		SetPlatformStateFlag(EPlatformStateType::Locked, true);
	}
	else
	{		
		SetPlatformStateFlag(EPlatformStateType::Locked, false);
	}
	
	ApplyMiniNodeVisual();
}

void AMetropiaBattleBoardPlatformActor::ApplyMiniNodeVisual()
{
	if (!miniMapNodeActor)
	{
		return;
	}

	// note 임시, 해당 구역이 탈추구면 무조건 초록색으로 표시
	if (NodeData.bIsEscapable)
	{
		miniMapNodeActor->OnActiveEscape();
		return;	
	}	
	if (NodeData.NodeType == EBoardNodeType::EBN_Hunting)
	{
		miniMapNodeActor->OnActiveHunting();
		return;
	}
	if (NodeData.NodeType == EBoardNodeType::EBN_Medical)
	{
		miniMapNodeActor->OnActiveMedical();
		return;
	}
	
	const bool bIsLocked = HasPlatformStateFlag(EPlatformStateType::Locked);

	if (PlatformStateFlags == static_cast<int32>(EPlatformStateType::None))
	{
		// 기본
		miniMapNodeActor->ResetMaterial();
	}
	else
	{
		miniMapNodeActor->OnActiveLock();
		// note 상태 추가되면 위 코드와 같이 추가
	}
}

void AMetropiaBattleBoardPlatformActor::DrawConnectedPlatforms(TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>>& connectedPlatforms, FColor lineColor)
{
	if (connectedPlatforms.IsEmpty())
	{
		return;
	}
	
	// 월드가 없으면 처리하지 않음
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 현재 액터 위치
	const FVector StartLocation = GetActorLocation();

	// 연결된 플랫폼 액터들을 순회
	for (const TObjectPtr<AMetropiaBattleBoardPlatformActor>& NextPlatformActor : connectedPlatforms)
	{
		if (!IsValid(NextPlatformActor))
		{
			continue;
		}

		const FVector EndLocation = NextPlatformActor->GetActorLocation();

		const FVector Direction = EndLocation - StartLocation;
		if (Direction.IsNearlyZero())
		{
			continue;
		}

		const FVector Forward = Direction.GetSafeNormal();

		// 기본 연결 선
		DrawDebugLine(
			World,
			StartLocation,
			EndLocation,
			lineColor,
			false,
			0.0f,
			0,
			5.0f
		);

		// 도착 지점 표시
		DrawDebugSphere(
			World,
			EndLocation,
			20.0f,
			12,
			FColor::Yellow,
			false,
			0.0f,
			0,
			1.5f
		);

		// 연결선 중간 지점들에 NextPlatformActor 방향을 나타내는 꺾쇠(>) 모양 3개 표시
		const int32 ArrowCount = 3;
		const float ArrowLength = 60.0f;
		const float ArrowAngleDegree = 35.0f;

		const FVector LeftWingDirection =
			Forward.RotateAngleAxis(180.0f - ArrowAngleDegree, FVector::UpVector);

		const FVector RightWingDirection =
			Forward.RotateAngleAxis(180.0f + ArrowAngleDegree, FVector::UpVector);

		
		float pos[4] = { 0.0f, 0.4f, 0.5f, 0.6f };
		for (int32 ArrowIndex = 1; ArrowIndex <= ArrowCount; ++ArrowIndex)
		{
			const float Alpha = pos[ArrowIndex];

			const FVector ArrowTipLocation = FMath::Lerp(
				StartLocation,
				EndLocation,
				Alpha
			);

			const FVector LeftWingEnd =
				ArrowTipLocation + LeftWingDirection * ArrowLength;

			const FVector RightWingEnd =
				ArrowTipLocation + RightWingDirection * ArrowLength;

			DrawDebugLine(
				World,
				ArrowTipLocation,
				LeftWingEnd,
				lineColor,
				false,
				0.0f,
				0,
				5.0f
			);

			DrawDebugLine(
				World,
				ArrowTipLocation,
				RightWingEnd,
				lineColor,
				false,
				0.0f,
				0,
				5.0f
			);
		}
	}
}
