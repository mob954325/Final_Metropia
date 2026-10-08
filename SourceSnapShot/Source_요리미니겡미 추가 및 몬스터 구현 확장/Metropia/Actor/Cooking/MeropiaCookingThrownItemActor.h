#pragma once

#include "CoreMinimal.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "MeropiaCookingThrownItemActor.generated.h"

class USphereComponent;
class UProjectileMovementComponent;

/**
 * @brief 던지기 GA가 스폰하는, 포물선으로 날아가는 아이템. 도마/손님 테이블 같은
 *        IMeropiaCookingItemReceiverInterface 구현체와 겹치면 아이템을 넘긴다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingThrownItemActor : public AMetropiaItemActor
{
	GENERATED_BODY()

public:
	AMeropiaCookingThrownItemActor();

	void LaunchInDirection(const FVector& Direction, float Speed);

	UFUNCTION(BlueprintPure, Category="Cooking|Throw")
	UProjectileMovementComponent* GetProjectileMovementComponent() const { return ProjectileMovementComponent; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnDetectReceiver(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category="Cooking|Throw")
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, Category="Cooking|Throw")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;
};
