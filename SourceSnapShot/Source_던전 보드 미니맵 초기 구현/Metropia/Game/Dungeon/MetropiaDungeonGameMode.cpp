/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */


#include "MetropiaDungeonGameMode.h"

#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardMapManagerActor.h"
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardInputComponent.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"

void AMetropiaDungeonGameMode::BeginPlay()
{
	Super::BeginPlay();

	SetBoardTimer();
}

void AMetropiaDungeonGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

/**
 * @brief 월드에 배치된 MapManager를 초기화하고 플레이어 생성 후 맵에 랜덤 배치한다.
 * @details AMetropiaSubwayMapManagerActor가 월드에 배치되어 있다는 가정에 진행된다.
 *			해당 클래스에서 수집한 StaionPlatformActor 클래스 중 랜덤 배치를 한다.
 */
void AMetropiaDungeonGameMode::PostLogin(APlayerController* NewPlayer)
{	
	// note
	// 서버 측면에서는 Super::PostLogin 이후로 PlayerState를 받는게 보장됨.
	// 클라이언트 측면에서는 Super::PostLogin 이후 즉시 PlayerState를 사용하려하면 nullptr일 수 있음.
	
	Super::PostLogin(NewPlayer);
	
	// piece actor spawn
	UMetropiaBattleBoardInputComponent* battleBoardInputComp = NewPlayer->GetComponentByClass<UMetropiaBattleBoardInputComponent>();
	if (!IsValid(battleBoardInputComp))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : Can't found UMetropiaBattleBoardInputComponent at playerController"));
		return;
	}
	
	AMetropiaDungeonPlayerState* playerState = NewPlayer->GetPlayerState<AMetropiaDungeonPlayerState>();
	if (!IsValid(playerState))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaGameMode::PostLogin : Can't cast to AMetropiaPlayerState"));
		return;
	}			
	
	AMetropiaBattleBoardMapManagerActor* MapManager = FindMapManager();
	MapManager->EnsureInitialized();	
	
	EStationLineType outType;
	AMetropiaBattleBoardPlatformActor* outPlatform;
	
	// 플레이어를 배치한다.
	FVector SpawnLocation = MapManager->GetRandomSpawnLocation(outType, outPlatform);
	playerState->SetCurrentLocationData({outType, outPlatform });
	NewPlayer->GetPawn()->SetActorLocation(SpawnLocation);
}

void AMetropiaDungeonGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
}

AMetropiaBattleBoardMapManagerActor* AMetropiaDungeonGameMode::FindMapManager()
{
	return Cast<AMetropiaBattleBoardMapManagerActor>(UGameplayStatics::GetActorOfClass(
		   GetWorld(),
		   AMetropiaBattleBoardMapManagerActor::StaticClass()));
}

/**
 * @brief 매 1초마다 루프 도는 타이머 만들기
 * @details 
 *	1. CreateWeakLambda로 this 체크해서 타이머 추가
 *	2. 매 루프 시 leftTime감소 
 *	3. leftTime값이 0이면 라운드 증가
 *		3.1 최대 라운드면 타이머 제거
 */
void AMetropiaDungeonGameMode::SetBoardTimer()
{
	GetWorldTimerManager().SetTimer(
BoardTimerHandle, FTimerDelegate::CreateWeakLambda(this,[this]()
{
		AMetropiaDungeonGameState* GS = GetGameState<AMetropiaDungeonGameState>();
		if (GS != nullptr)
		{
			int32 leftTime = GS->GetLeftBoardTime();
			leftTime--;
			GS->SetLeftBoardTime(leftTime); // 타이머 감소
				
			if (leftTime == 0)
			{					
				if (GS->GetCurrentRound() >= GS->GetMaxRound()) // 최대 라운드 -> 타이머 제거
				{
					UE_LOG(LogTemp, Warning, TEXT("Game Over !"));	
					UKismetSystemLibrary::PrintString(GetWorld(), TEXT("최고 라운드 수에 도달했습니다. 타이머를 제거합니다."));
					GetWorldTimerManager().ClearTimer(BoardTimerHandle);
				}
				else // 라운드 상승
				{
					UE_LOG(LogTemp, Warning, TEXT("Next Round !"));					
						
					GS->SetCurrentRound(GS->GetCurrentRound() + 1);
					GS->SetLeftBoardTime(GS->GetMaxLeftBoardTime());
				}
			}
		}			
	}),
	1.0f, // 1초마다
	true, // 루프
	0.0f // 첫 딜레이 x
	);
}

void AMetropiaDungeonGameMode::StopBoardTimer()
{
	GetWorldTimerManager().ClearTimer(BoardTimerHandle);
}

void AMetropiaDungeonGameMode::ResetRound()
{
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS == nullptr) return;
	
	GS->SetCurrentRound(1);
}

void AMetropiaDungeonGameMode::ResetTime()
{
}
