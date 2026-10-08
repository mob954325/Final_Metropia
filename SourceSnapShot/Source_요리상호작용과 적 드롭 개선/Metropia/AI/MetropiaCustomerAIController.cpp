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
	
	MoveToLocation(Customer->GetReturnPosition(), AcceptRaidus);	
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
	
	if (Customer->GetState() == EMetropiaCookingCustomerState::MovingToTable)
	{
		Customer->OnReachedTable();
	}	
	else if (Customer->GetState() == EMetropiaCookingCustomerState::Leaving)
	{
		Customer->OnReachedReturnPoint();		
	}
}
