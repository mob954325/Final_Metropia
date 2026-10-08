#include "MetropiaBTTask_PlayMontage.h"

#include "AIController.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Components/GAS/MetropiaCombatComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"

UMetropiaBTTask_PlayMontage::UMetropiaBTTask_PlayMontage()
{
	NodeName = "Play Montage";
	bCreateNodeInstance = true;
}

EBTNodeResult::Type UMetropiaBTTask_PlayMontage::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AMetropiaEnemyAIControllerBase* controller = Cast<AMetropiaEnemyAIControllerBase>(OwnerComp.GetAIOwner());
	if (!controller)
	{
		return EBTNodeResult::Failed;
	}
	
	AMetropiaEnemyCharacterBase* CharacterBase = Cast<AMetropiaEnemyCharacterBase>(controller->GetPawn());
	if (!CharacterBase)
	{
		return EBTNodeResult::Failed;
	}
	
	// 몽타주 실행하기
	if (!TargetMontageTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EBTNodeResult::Type UMetropiaBTTask_PlayMontage : TargetMontageTag is invaild"));
		return EBTNodeResult::Failed;
	}
	
	UMetropiaCombatComponent* combatComp = CharacterBase->GetComponentByClass<UMetropiaCombatComponent>();
	if (!combatComp)
	{
		UE_LOG(LogTemp, Error, TEXT("EBTNodeResult::Type UMetropiaBTTask_PlayMontage : UMetropiaCombatComponent is invaild"));
		return EBTNodeResult::Failed;
	}
	FMontageTagContainer MontageTagContainer = combatComp->GetMontageTagContainerByTag(TargetMontageTag);
	
	if (!IsValid(MontageTagContainer.Montage))
	{
		return EBTNodeResult::Failed;
	}

	// 종료 콜백에서 사용할 데이터 저장
	CachedOwnerComp = &OwnerComp;
	bTaskActive = true;
	
	// 몽타주 종료 델리게이트 추가하기 
	UAnimInstance* AnimInstance = CharacterBase->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("EBTNodeResult::Type UMetropiaBTTask_PlayMontage : UAnimInstance is invaild"));
		return EBTNodeResult::Failed;
	}
	
	const float Duration = CharacterBase->PlayAnimMontage(MontageTagContainer.Montage);
	if (Duration <= 0.0f)
	{
		return EBTNodeResult::Failed;
	}
	
	FOnMontageEnded MontageEndedDelegate;
	MontageEndedDelegate.BindUObject(this, &UMetropiaBTTask_PlayMontage::OnMontageEnd);	
	AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, MontageTagContainer.Montage);
	
	return EBTNodeResult::InProgress;
}

void UMetropiaBTTask_PlayMontage::OnMontageEnd(UAnimMontage* monatage, bool bInterrupted)
{
	if (!bTaskActive)
	{
		return;
	}

	UBehaviorTreeComponent* OwnerComp = CachedOwnerComp.Get();
	if (!IsValid(OwnerComp))
	{
		ClearCachedData();
		return;
	}

	const EBTNodeResult::Type Result = bInterrupted ? EBTNodeResult::Failed : EBTNodeResult::Succeeded;

	ClearCachedData();
	FinishLatentTask(*OwnerComp, Result);
}

void UMetropiaBTTask_PlayMontage::ClearCachedData()
{
	bTaskActive = false;
	CachedOwnerComp.Reset();
}
