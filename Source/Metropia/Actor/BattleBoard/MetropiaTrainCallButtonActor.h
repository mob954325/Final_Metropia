// 1. CallButton
// 2. Station::RequestTrain()
// 3. Train::Arrive()
// 4. Timeline Play
// 5. Spline 따라 Train Actor 이동
// 6. 도착
// 7. 문 열기

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaTrainCallButtonActor.generated.h"

class AMetropiaEnemySpawnerActor;
class AMetropiaTrainArea;
/**
 * @brief TrainArea 엑터를 부르는 함수로 일정 시간 후 TrainArea가 온다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaTrainCallButtonActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:	
	AMetropiaTrainCallButtonActor();
	virtual void BeginPlay() override;
	
	UFUNCTION()
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaTrainArea> TargetTrain;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaEnemySpawnerActor> WaveSpawner;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Audio")
	FName InteractionSFXID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Wave", meta = (ClampMin = "0.0", Units = "s"))
	float TrainArriveDelay = 2.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Wave", meta = (ClampMin = "0.0", Units = "s"))
	float DoorOpenDelay = 2.f;
	
	// 스크린 도어 빛 제어용 함수 
	UFUNCTION(BlueprintImplementableEvent)
	void PlayTrainLight(bool isPlay);
	
	// 스크린 도어 문 애니메이션 실행용 함수
	UFUNCTION(BlueprintImplementableEvent)
	void PlayTrainOpen(bool isReverse);	
	
private:
	
	UFUNCTION()
	void OnWaveComplete();
	void DoorSequenceTimerEnd();
	void OnWaveCompleteTimerEnd();

	FTimerHandle WaveCompleteTimerHandle;
	FTimerHandle DoorSequenceTimerHandle;
};