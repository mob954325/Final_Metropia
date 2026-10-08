#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CookingLevelChangeVolumeActor.generated.h"

class UBoxComponent;
class UPrimitiveComponent;

/** 
 * @brief 레벨의 첫 방문과 재방문에 따라 이동할 전투 레벨을 선택한다. 
 * @author 이성호
 */
UCLASS()
class METROPIA_API ACookingLevelChangeVolumeActor : public AActor
{
	GENERATED_BODY()

public:
	ACookingLevelChangeVolumeActor();

	UFUNCTION(BlueprintPure, Category="Cooking|Level")
	TSoftObjectPtr<UWorld> GetTargetLevel() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Trigger")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Level")
	TSoftObjectPtr<UWorld> FirstVisitLevel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Level")
	TSoftObjectPtr<UWorld> SubsequentVisitLevel;

private:
	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bLevelChangeRequested = false;
};
