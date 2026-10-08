#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaElevatorActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActorInteractElevator);

class USphereComponent;
class APlayerController;
class UBattleResultActivatableWidget;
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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UFUNCTION(BlueprintCallable)
	void ChangeToTargetLevel();

	// 탈출 조건과 문 열기 연출이 완료된 뒤 블루프린트에서 호출한다.
	UFUNCTION(BlueprintCallable, Category="Elevator|Trigger")
	void EnableExitTrigger();

	UFUNCTION(BlueprintCallable, Category="Elevator|Trigger")
	void DisableExitTrigger();

	UFUNCTION(BlueprintPure, Category="Elevator|Trigger")
	bool IsExitTriggerEnabled() const { return bExitTriggerEnabled; }

	// 트리거 진입 시 호출되며, 블루프린트에서 엘리베이터 시퀀스를 재생한다.
	UFUNCTION(BlueprintImplementableEvent, Category="Elevator")
	void PlayElevatorSequence();
	
	UPROPERTY(BlueprintAssignable, Category="Elevator")
	FActorInteractElevator OnInteractToElevator; // 인터렉션 시 호출된 델리게이트
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Elevator|Level")
	TSoftObjectPtr<UWorld> LevelToOpen;

	// 트리거 진입 후 표시할 결과 위젯 클래스를 블루프린트에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Elevator|Result")
	TSubclassOf<UBattleResultActivatableWidget> ResultWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Elevator|Result", meta=(ClampMin="0.0", UIMin="0.0"))
	float ResultDisplayDelay = 1.5f;
	
private:
	// 자동화 테스트에서 트리거와 기존 정산 예약의 연동을 검증한다.
	friend class FMetropiaElevatorTriggerTest;

	bool bExitTriggerEnabled = false;

	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ShowResultWidget();

	UPROPERTY(Transient)
	TObjectPtr<UBattleResultActivatableWidget> ResultWidget;

	TWeakObjectPtr<APlayerController> ResultPlayerController;
	FTimerHandle ResultDisplayTimerHandle;
	bool bResultDisplayRequested = false;

	UPROPERTY(EditDefaultsOnly, Category="Elevator", meta=(AllowPrivateAccess=true))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, Category="Elevator", meta=(AllowPrivateAccess=true))
	TObjectPtr<USphereComponent> TriggerSphereComponent;
};
