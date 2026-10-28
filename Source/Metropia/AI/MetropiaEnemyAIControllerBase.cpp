#include "MetropiaEnemyAIControllerBase.h"

#include "BrainComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Enemy/MetropiaEnemyStatsDataAsset.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Sight.h"

AMetropiaEnemyAIControllerBase::AMetropiaEnemyAIControllerBase()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight"));
}

void AMetropiaEnemyAIControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	SetGenericTeamId(FGenericTeamId(2));
	// 시야 감지 대신 블랙보드 초기화 시 플레이어를 직접 추격 대상으로 지정한다.
	// InitializeSence(InPawn);
	// InitializePerceptionDelegate();

	if (RunBTAsset && ShouldRunBehaviorTreeOnPossess())
	{
		UBlackboardComponent* BlackboardComponent = nullptr;
		if (UseBlackboard(RunBTAsset->BlackboardAsset, BlackboardComponent))
		{
			SetState(EEnemyState::Idle);
			ReevaluateSight();
			RunBehaviorTree(RunBTAsset);
		}
	}
}

void AMetropiaEnemyAIControllerBase::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(PlayerSearchTimer);
	Super::OnUnPossess();
}
bool AMetropiaEnemyAIControllerBase::ShouldRunBehaviorTreeOnPossess() const
{
	return bShouldRunBehaviorTreeOnPossess;
}

/**
 * @brief 추격 목표 업데이트 함수
 * @authors 이성호
 * @param Actor 추격할 엑터
 * @param Stimulus 시뮬레이터 타입?
 */
void AMetropiaEnemyAIControllerBase::ProcessTargetUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// 시야 감지 결과가 추격 대상 및 상태를 변경하지 않도록 기존 판정을 비활성화한다.
	/*
	if(!Blackboard)
	{
		return;
	}
	
	AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(GetPawn());
	if (enemy && enemy->GetState() == EEnemyState::Dead)
	{
		return;
	}
	
	// Idle -> Chase로 BB 파라미터 변경
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{		
		AMetropiaCharacter* player = Cast<AMetropiaCharacter>(Actor);
		if (!player || !enemy)
		{
			return;
		}
		
		if (Stimulus.WasSuccessfullySensed()) //Seed
		{			
			SetBlackBoardValue(player);			
			SetState(EEnemyState::Chase);
		}
		else // dont seen
		{
			Blackboard->SetValueAsObject(playerKeyName, nullptr);
		}
	}
	*/
}

void AMetropiaEnemyAIControllerBase::ProcessTargetForgotten(AActor* Actor)
{
	if (!IsValid(Actor)) return;	
	UE_LOG(LogTemp, Warning, TEXT("AMetropiaEnemyAIControllerBase::ProcessTargetForgotten : Forgotten %s"), *Actor->GetName());
}

FName AMetropiaEnemyAIControllerBase::GetPlayerKeyName() const
{
	return playerKeyName;
}

void AMetropiaEnemyAIControllerBase::StopAILogic()
{
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);

	if (BrainComponent)
	{
		BrainComponent->StopLogic(TEXT("Enemy Ai logic stopped"));
	}
}

void AMetropiaEnemyAIControllerBase::ResetForReuse()
{
	GetWorldTimerManager().ClearTimer(PlayerSearchTimer);
	StopAILogic();

	// 이전 생의 플레이어/목표/상태 값이 남아 있으면 다음 생의 BT가 그 값으로 시작한다.
	if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
	{
		if (UBlackboardData* BlackboardAsset = BlackboardComponent->GetBlackboardAsset())
		{
			BlackboardComponent->InitializeBlackboard(*BlackboardAsset);
		}
	}
}

bool AMetropiaEnemyAIControllerBase::RunBehaviorTreeAsset()
{
	if (!RunBTAsset)
	{
		return false;
	}

	if (UBrainComponent* brain = GetBrainComponent();
		brain && brain->IsRunning())
	{
		return true; // behavior tree가 이미 실행 중임.
	}

	return RunBehaviorTree(RunBTAsset);
}

/**
 * @brief 시야 판정 없이 플레이어를 찾아 추격 대상으로 지정합니다.
 * @author 이성호
 */
void AMetropiaEnemyAIControllerBase::ReevaluateSight()
{
	if (!Blackboard || !IsValid(GetPawn())) return;

	AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(GetPawn());
	if (!Enemy || Enemy->GetState() == EEnemyState::Dead) return;

	// Chase 차단 중에는 플레이어를 추격 대상으로 지정하지 않는다. (블랙보드에 플레이어를 넣으면 BT가 따라갈 수 있다.)
	if (Enemy->IsChaseBlocked()) return;

	// 기존 시야 재평가를 보존하되 감지 목록 대신 월드의 플레이어를 참조한다.
	/*
	if (!Blackboard) return;  

	TArray<AActor*> PerceivedActors;
	Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), PerceivedActors);

	// 플레이어 찾기
	for (AActor* Actor : PerceivedActors)
	{
		if (AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(Actor))
		{
			SetBlackBoardValue(Player);
			SetState(EEnemyState::Chase);
			break;
		}
	}
	*/
	AMetropiaCharacter* Player = Cast<AMetropiaCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player))
	{
		// 플레이어 컨트롤러가 아직 빙의하지 않은 스폰 초기에도 캐릭터를 찾는다.
		for (TActorIterator<AMetropiaCharacter> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It))
			{
				Player = *It;
				break;
			}
		}
	}

	if (IsValid(Player))
	{
		GetWorldTimerManager().ClearTimer(PlayerSearchTimer);
		SetBlackBoardValue(Player);
		SetState(EEnemyState::Chase);
	}
	else
	{
		// 적이 플레이어보다 먼저 생성된 경우에도 시야 감지 없이 초기 추격을 시작한다.
		GetWorldTimerManager().SetTimer(PlayerSearchTimer, this, &AMetropiaEnemyAIControllerBase::ReevaluateSight, 0.2f, false);
	}
}

void AMetropiaEnemyAIControllerBase::SetState(EEnemyState NewState)
{
	AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(GetPawn());
	if (!Enemy || Enemy->GetState() == EEnemyState::Dead)
	{
		ClearFocus(EAIFocusPriority::Gameplay);		
		
		return;
	}

	// 상태 변경 갱신
	Enemy->SetState(NewState);
	
	UBlackboardComponent* bb = GetBlackboardComponent();
	if (!bb)
	{
		UE_LOG(LogTemp, Warning, TEXT("AEnemyAIControllerBase::ProcessTargetForgotten : BlackBoard is empty"));
		return;
	}
	bb->SetValueAsEnum(stateStateKeyName, (uint8)Enemy->GetState());
}

void AMetropiaEnemyAIControllerBase::InitializeSence(APawn* InPawn)
{
	if (AMetropiaEnemyCharacterBase* enemyCharacter = Cast<AMetropiaEnemyCharacterBase>(InPawn))
	{
		const UMetropiaEnemyStatsDataAsset* StatsData = enemyCharacter->GetStatsData();
		if (sight && StatsData)
		{
			const FEnemyStats& EnemyStats = StatsData->EnemyStats;
			sight->SightRadius = EnemyStats.SightRadius;
			sight->LoseSightRadius = FMath::Max(EnemyStats.LoseSightRadius, EnemyStats.SightRadius); // LoseSight가 값이 더 낮으면 안되기 때문에 추가
			sight->PeripheralVisionAngleDegrees = EnemyStats.VisionAngle; 
			sight->DetectionByAffiliation.bDetectEnemies = true;
			sight->DetectionByAffiliation.bDetectFriendlies = false;
			sight->DetectionByAffiliation.bDetectNeutrals = false;	
			
			Perception->ConfigureSense(*sight);
			Perception->SetDominantSense(*sight->GetSenseImplementation());
		}
	}
}

void AMetropiaEnemyAIControllerBase::InitializePerceptionDelegate()
{
	if (Perception)
	{
		Perception->OnTargetPerceptionUpdated.AddDynamic(this, &AMetropiaEnemyAIControllerBase::ProcessTargetUpdated);
		Perception->OnTargetPerceptionForgotten.AddDynamic(this, &AMetropiaEnemyAIControllerBase::ProcessTargetForgotten);		
	}
}

void AMetropiaEnemyAIControllerBase::SetBlackBoardValue(AMetropiaCharacter* player) const
{
	Blackboard->SetValueAsObject(playerKeyName, player); // Object = player					
	Blackboard->SetValueAsVector(targetPositionKeyName, player->GetActorLocation()); // 이동할 위치 지정
	const float Distance = FVector::Dist2D(GetPawn()->GetActorLocation(), player->GetActorLocation());	
	Blackboard->SetValueAsFloat(distanceKeyName, Distance);
}
