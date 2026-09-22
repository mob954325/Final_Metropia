#include "MetropiaEnemyAIControllerBase.h"

#include "BrainComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "BehaviorTree/BlackboardComponent.h"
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
	InitializeSence(InPawn);
	
	if (RunBTAsset && bShouldRunBehaviorTreeOnPossess)
	{
		RunBehaviorTree(RunBTAsset);
	}

	SetState(EEnemyState::Idle);
	InitializePerceptionDelegate();
}

void AMetropiaEnemyAIControllerBase::OnUnPossess()
{
	Super::OnUnPossess();
}

/**
 * @brief 추격 목표 업데이트 함수
 * @authors 이성호
 * @param Actor 추격할 엑터
 * @param Stimulus 시뮬레이터 타입?
 */
void AMetropiaEnemyAIControllerBase::ProcessTargetUpdated(AActor* Actor, FAIStimulus Stimulus)
{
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
 * @brief AiPerecption의 Sight를 재평가합니다.
 * @author 이성호
 */
void AMetropiaEnemyAIControllerBase::ReevaluateSight()
{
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
	bb->SetValueAsEnum(stateStateKeyName, (uint8)NewState);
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
