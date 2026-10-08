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

private:
	bool GetMouseTargetLocation(FVector& OutTargetLocation) const;
	void FaceTargetLocal(const FVector& TargetLocation) const;

	UFUNCTION(Server, Unreliable)
	void ServerFaceMouseTarget(const FVector& TargetLocation);

private:
	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	bool bEnableMouseChasing = true;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", UIMin="0.0"))
	float ServerUpdateInterval = 0.05f;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	TEnumAsByte<ECollisionChannel> MouseTraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing", meta=(ClampMin="0.0", UIMin="0.0"))
	float MouseTraceFallbackDistance = 10000.f;

	UPROPERTY(EditAnywhere, Category="Mouse Chasing")
	bool bOverrideMovementRotation = true;

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaCharacter> OwnerCharacter;

	float ServerUpdateElapsedTime = 0.f;
};
