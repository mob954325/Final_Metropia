/*
* [261006] 열차 호출 경고와 웨이브 완료 안내 문구 및 효과 행 설정 추가
* [261006] 안내 문구 직접 보유를 문구 DT RowName 지정으로 변경
* @date 2026-10-06
*/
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

class ALevelSequenceActor;
class ULevelSequencePlayer;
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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION()
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaTrainArea> TargetTrain;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaEnemySpawnerActor> WaveSpawner;

	// 레벨에 배치한 대기 연출 시퀀스를 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Train|Sequence")
	TObjectPtr<ALevelSequenceActor> WaitingSequenceActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Sequence")
	bool bLoopWaitingSequence = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Audio")
	FName InteractionSFXID;

	// 문구 DT(DT_InteractionNoticeTexts)에서 호출 경고 문구를 찾을 RowName
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Train|Notice")
	FName CallWarningTextRow = TEXT("TrainWarning");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Train|Notice")
	FName CallWarningEffectRow = TEXT("Warning");

	// 문구 DT(DT_InteractionNoticeTexts)에서 열차 도착 안내 문구를 찾을 RowName
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Train|Notice")
	FName TrainReadyTextRow = TEXT("TrainReady");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Train|Notice")
	FName TrainReadyEffectRow = TEXT("Ready");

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
	void StartWaitingSequence();
	void StopWaitingSequence();

	// 시작한 플레이어를 보관하여 참조 프로퍼티가 바뀌어도 같은 연출을 정리한다.
	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> ActiveWaitingSequencePlayer;

	
	UFUNCTION()
	void OnWaveComplete();
	UFUNCTION()
	void OnWaveSpawnFailed(FName Reason);

	void BindWaveSpawner();
	void UnbindWaveSpawner();

	UPROPERTY(Transient)
	TObjectPtr<AMetropiaEnemySpawnerActor> BoundWaveSpawner;

	bool bCallStarted = false;
	bool bWaveCompleted = false;
	bool bCallFailed = false;

	void DoorSequenceTimerEnd();
	void OnWaveCompleteTimerEnd();

	FTimerHandle WaveCompleteTimerHandle;
	FTimerHandle DoorSequenceTimerHandle;
};
