#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaElevatorActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActorInteractElevator);

class USphereComponent;
/**
 * @brief 레벨 이동 기능을 제공하는 엘레베이터 엑터 
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaElevatorActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	AMetropiaElevatorActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UFUNCTION(BlueprintCallable)
	void ChangeToTargetLevel();
	
	UPROPERTY(BlueprintAssignable, Category="Elevator")
	FActorInteractElevator OnInteractToElevator; // 인터렉션 시 호출된 델리게이트
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Elevator|Level")
	TSoftObjectPtr<UWorld> LevelToOpen;
	
private:
	UPROPERTY(EditDefaultsOnly, Category="Elevator", meta=(AllowPrivateAccess=true))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, Category="Elevator", meta=(AllowPrivateAccess=true))
	TObjectPtr<USphereComponent> TriggerSphereComponent;
};
