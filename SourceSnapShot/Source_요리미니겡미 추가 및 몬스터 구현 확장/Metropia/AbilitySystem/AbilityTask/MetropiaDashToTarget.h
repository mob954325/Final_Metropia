#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "MetropiaDashToTarget.generated.h"

class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMetropiaDashToTargetDelegate);

UCLASS()
class METROPIA_API UMetropiaDashToTarget : public UAbilityTask
{
	GENERATED_BODY()

public:
	UMetropiaDashToTarget();

	static UMetropiaDashToTarget* CreateDashToTarget(
		UGameplayAbility* OwningAbility,
		APawn* InPawn,
		const FVector& InTargetLocation,
		float InDashSpeed,
		float InDashDistance,
		float InMaxDashTime,
		float InReachDistance,
		float InStuckTimeLimit,
		float InStuckMoveRatio);

	UPROPERTY(BlueprintAssignable)
	FMetropiaDashToTargetDelegate OnCompleted;

	UPROPERTY(BlueprintAssignable)
	FMetropiaDashToTargetDelegate OnFailed;

private:
	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;

	void FinishTask(bool bSucceeded);

	UPROPERTY()
	TObjectPtr<APawn> DashPawn;

	FVector TargetLocation = FVector::ZeroVector;
	FVector StartLocation = FVector::ZeroVector;
	FVector DashEndLocation = FVector::ZeroVector;
	FVector DashDirection = FVector::ZeroVector;
	FVector LastLocation = FVector::ZeroVector;

	float ElapsedTime = 0.f;
	float StuckTime = 0.f;
	float DashSpeed = 0.f;
	float DashDistance = 0.f;
	float MaxDashTime = 0.f;
	float ReachDistance = 0.f;
	float StuckTimeLimit = 0.f;
	float StuckMoveRatio = 0.f;

	bool bFinished = false;
};
