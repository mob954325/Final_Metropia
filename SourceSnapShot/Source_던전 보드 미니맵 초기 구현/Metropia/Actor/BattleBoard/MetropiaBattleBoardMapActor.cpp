#include "MetropiaBattleBoardMapActor.h"

#include "MetropiaBattleBoardPlayerPieceActor.h"
#include "MetropiaBattleBoardPlatformActor.h"

#include "MetropiaBattleBoardMapManagerActor.h"
#include "MetropiaBattleBoardMapNodeActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

class AMetropiaBattleBoardMapManagerActor;

AMetropiaBattleBoardMapActor::AMetropiaBattleBoardMapActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	
	// 컴포넌트 배치
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
	
	springArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraSpringArm"));
	springArmComponent->SetupAttachment(RootComponent);
	
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("MiniMapCamera"));
	CameraComponent->SetupAttachment(springArmComponent);
}

void AMetropiaBattleBoardMapActor::BeginPlay()
{
	Super::BeginPlay();	
}

void AMetropiaBattleBoardMapActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void AMetropiaBattleBoardMapActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

/**
 * @brief SubwayMapManager를 찾아서 지하철 미니맵 엑터를 구성한다.
 * @details SubwayMapManager을 찾아서 엑터 배열의 위치를 참조해서 재구성함.
 *	1. 월드에서 SubwayMapManager 찾기
 *	2. platformMap 순회하면서 NodeActor 축소 배치
 */
void AMetropiaBattleBoardMapActor::GenerateMiniMap()
{
	if (!GetWorld())
	{
		return;
	}

	if (!NodeActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("NodeActorClass is not set."));
		return;
	}

	AMetropiaBattleBoardMapManagerActor* SubwayMapManager = 
		Cast<AMetropiaBattleBoardMapManagerActor>(UGameplayStatics::GetActorOfClass(
		GetWorld(),
		AMetropiaBattleBoardMapManagerActor::StaticClass()));
	
	if (!SubwayMapManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("SubwayMapManager not found."));
		return;
	}

	SubwayMapManager->EnsureInitialized();

	const FVector MiniMapOrigin = GetActorLocation();
	for (const TPair<EStationLineType, FStationPlatformArray>& Pair : SubwayMapManager->platformMap)
	{
		const FStationPlatformArray& PlatformArray = Pair.Value;

		for (AMetropiaBattleBoardPlatformActor* PlatformActor : PlatformArray.Platforms)
		{
			if (!IsValid(PlatformActor))
			{
				continue;
			}

			const FVector PlatformWorldLocation = PlatformActor->GetActorLocation();

			// 월드 좌표를 0.1배로 축소해서 미니맵 액터 위치 기준으로 배치
			const FVector MiniMapLocation = MiniMapOrigin + PlatformWorldLocation * MiniMapScale;

			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;

			AMetropiaBattleBoardMapNodeActor* SpawnedNode = GetWorld()->SpawnActor<AMetropiaBattleBoardMapNodeActor>(
				NodeActorClass,
				MiniMapLocation,
				FRotator::ZeroRotator,
				SpawnParams
			);

			if (IsValid(SpawnedNode))
			{
				// MiniMapActor의 자식처럼 붙임
				SpawnedNode->AttachToActor(
					this,
					FAttachmentTransformRules::KeepWorldTransform
				);
				
				// 데이터 저장 ( 플랫폼 <-> 미니맵 )
				SpawnedNode->SetActorScale3D(FVector(NodeActorScale));
				SpawnedNode->SetPlatformActor(PlatformActor);
				PlatformActor->SetMiniMapNodeActor(SpawnedNode);
				
				NodeActors.Add(SpawnedNode);
			}
		} // station loop end
	} // type loop end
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
		element->SetActorHiddenInGame(isHidden);
		UPrimitiveComponent* Collider = element->GetComponentByClass<UPrimitiveComponent>();

		if (!IsValid(Collider))
		{
			continue;
		}

		Collider->SetCollisionProfileName(
			isHidden
				? FName(TEXT("NoCollision"))
				: FName(TEXT("BlockAllDynamic")),
			true // bUpdateOverlaps
		);
	}

	// 플레이어 스테이트의 피스엑터를 비활성화한다.
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (APlayerState* BasePlayerState : GameState->PlayerArray)
		{
			AMetropiaDungeonPlayerState* ps = Cast<AMetropiaDungeonPlayerState>(BasePlayerState);
			if (!IsValid(ps))
			{
				UE_LOG(LogTemp, Warning, TEXT("AMetropiaSubwayMiniMapActor::HiddenMap AMetropiaPlayerState is not valid."));				
				continue;
			}

			AMetropiaBattleBoardPlayerPieceActor* pieceActor = ps->GetPlayerPieceActor();
			if (!IsValid(pieceActor))
			{
				UE_LOG(LogTemp, Warning, TEXT("AMetropiaSubwayMiniMapActor::HiddenMap PlayerPieceActor is not valid."));
				continue;
			}			
			pieceActor->SetActorHiddenInGame(isHidden);
		}
	}
	
	this->SetActorHiddenInGame(isHidden);
	UE_LOG(LogTemp, Warning, TEXT("Subway MiniMap Actor is Hidden."));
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

	// 피스 엑터와 ps가 있는지 확인
	bool bAlreadyExists = false;
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (APlayerState* BasePlayerState : GameState->PlayerArray)
		{
			AMetropiaDungeonPlayerState* MainBoardPS = Cast<AMetropiaDungeonPlayerState>(BasePlayerState);
			if (!IsValid(MainBoardPS))
			{
				continue;
			}

			AMetropiaBattleBoardPlayerPieceActor* PieceActor = MainBoardPS->GetPlayerPieceActor();
			if (!IsValid(PieceActor))
			{
				continue;
			}

			if (PieceActor->OwnerPlayerState == ps)
			{
				bAlreadyExists = true;
				break;
			}
		}
	}

	// 이미 존재함.
	if (bAlreadyExists)
	{
		UE_LOG(LogTemp, Display, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece skipped. Piece already exists. PlayerState=%s"),
			*ps->GetName());
		return true;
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

	ps->SetPlayerPiece(SpawnedPiece);
	SpawnedPiece->SetLocationByData(ps);

	UE_LOG(LogTemp, Display, TEXT("AMetropiaSubwayMiniMapActor::TryAddPlayerPiece succeeded. PlayerState=%s, Piece=%s"),
		*ps->GetName(),
		*SpawnedPiece->GetName());

	return true;
}
