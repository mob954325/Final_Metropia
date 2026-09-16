#include "MetropiaCustomerAIController.h"

#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "Navigation/PathFollowingComponent.h"

void AMetropiaCustomerAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
		
	ReceiveMoveCompleted.AddDynamic(this, &ThisClass::HandleMoveCompleted);
}

void AMetropiaCustomerAIController::OnUnPossess()
{
	Super::OnUnPossess();
	ReceiveMoveCompleted.RemoveDynamic(this, &ThisClass::HandleMoveCompleted);
}

void AMetropiaCustomerAIController::MoveToTable()
{
	const AMetropiaCookingCustomerCharacter* Customer = Cast<AMetropiaCookingCustomerCharacter>(GetPawn());
	if (!IsValid(Customer))
	{
		return;
	}
	
	const AMeropiaCookingCustomerTableActor* Table = Customer->GetAssignedTable();
	if (!IsValid(Table))
	{
		return;
	}
	
	MoveToLocation(Table->GetCustomerWaitTransform().GetLocation(), AcceptRaidus);	
}

void AMetropiaCustomerAIController::MoveToSpawnPoint()
{
	const AMetropiaCookingCustomerCharacter* Customer = Cast<AMetropiaCookingCustomerCharacter>(GetPawn());
	if (!IsValid(Customer))
	{
		return;
	}
	
	const AMeropiaCookingCustomerTableActor* Table = Customer->GetAssignedTable();
	if (!IsValid(Table))
	{
		return;
	}
	
	MoveToLocation(Customer->GetReturnPosition(), AcceptRaidus, false);	
}

void AMetropiaCustomerAIController::HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result)
{
	AMetropiaCookingCustomerCharacter* Customer = Cast<AMetropiaCookingCustomerCharacter>(GetPawn());
	if (!IsValid(Customer))
	{
		return;
	}
	
	if (Result != EPathFollowingResult::Success)
	{
		// 경로 이동 실패
		UE_LOG(LogTemp, Warning, TEXT("MoveTo 실패. Pawn=%s Result=%d"), *GetNameSafe(Customer), static_cast<int32>(Result));
		return;
	}
	
	// 성공
	if (Customer->GetState() == EMetropiaCookingCustomerState::MovingToTable)
	{
		AMeropiaCookingCustomerTableActor* table = Customer->GetAssignedTable();
		if (!table)
		{
			UE_LOG(LogTemp, Error, TEXT("customer table is nullptr"));
			return;
		}			
		
		if (Customer->GetTargetWaitSplineIndex() == 0) // 테이블이 맨 앞인지 확인하기
		{
			Customer->OnReachedTable();	
		}		
		
		Customer->SetState(EMetropiaCookingCustomerState::Waiting); // 대기로 변경
		Customer->StartPatienceTimer(); // 손님은 줄을 기달리는 동시에 바로 인내심 게이지가 시작된다.
	}	
	else if (Customer->GetState() == EMetropiaCookingCustomerState::Leaving)
	{
		Customer->OnReachedReturnPoint();		
	}
}
