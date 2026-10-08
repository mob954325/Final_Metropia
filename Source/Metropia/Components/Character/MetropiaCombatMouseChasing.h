#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "MetropiaCombatMouseChasing.generated.h"

class AMetropiaCharacter;

/**
 * @brief	캐릭터가 마우스 커서를 바라보게 만드는 컴포넌트 입니다
 * @author	이창진
 */

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCombatMouseChasing : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaCombatMouseChasing();

	void FaceMouseTarget(float DeltaTime);

protected:
	virtual void BeginPlay() override;

	static bool ShouldSkipFacingUpdate(bool bHasRollingTag);
	static FRotator ComputeFacingRotation(
		const FRotator& CurrentRotation,
		const FRotator& DesiredRotation,
		float DeltaTime,
		bool bIsAiming,
		float AimingRotationInterpSpeed,
		float AimingSnapThresholdDegrees);

private:
	bool GetMouseTargetLocation(FVector& OutTargetLocation) const;
	void FaceTargetLocal(const FVector& TargetLocation, float DeltaTime, bool bAllowAimSlowdown) const;
	bool IsOwnerRolling() const;
	bool IsOwnerCastingSkill() const;
	bool IsOwnerAiming() const;

	UFUNCTION(Server, Unreliable)
	void ServerFaceMouseTarget(const FVector& TargetLocation);

private:
	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	bool bEnableMouseChasing = true;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", UIMin="0.0"))
	float ServerUpdateInterval = 0.05f;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	TEnumAsByte<ECollisionChannel> MouseTraceChannel = ECC_GameTraceChannel3;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", UIMin="0.0"))
	float MouseTraceFallbackDistance = 10000.f;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	bool bOverrideMovementRotation = true;

	// 조준 중 몸통이 마우스를 따라 도는 속도(도/초). 0 이하면 즉시 돈다(FMath::RInterpConstantTo 규칙). ( KAN-793 )
	// 180 → 720으로 올려도 마우스를 위아래로 흔들 때 늦게 따라왔다. 덕코프처럼 바로 겨누도록 기본을 즉시(0)로 둔다.
	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", UIMin="0.0"))
	float AimingRotationInterpSpeed = 0.f;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", ClampMax="180.0", UIMin="0.0", UIMax="180.0"))
	float AimingSnapThresholdDegrees = 90.f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaCharacter> OwnerCharacter;

	float ServerUpdateElapsedTime = 0.f;
};
