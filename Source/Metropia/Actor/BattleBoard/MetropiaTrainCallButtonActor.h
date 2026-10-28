/*
* [261026] 지하철 호출 안내를 엘리베이터와 같은 탈출 타이머 박스에 표시(KAN-1057)
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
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

class UQuestInteractionComponent;

class ALevelSequenceActor;
class ULevelSequencePlayer;
class AMetropiaEnemySpawnerActor;
class AMetropiaTrainArea;
class UMetropiaEscapeTimerWidget;
/**
 * @brief TrainArea 엑터를 부르는 함수로 일정 시간 후 TrainArea가 온다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaTrainCallButtonActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;
	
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

	// 호출 대기·도착 안내를 띄울 위젯. 엘리베이터와 같은 WBP_EscapeTimer를 기본으로 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Train|Notice")
	TSubclassOf<UMetropiaEscapeTimerWidget> EscapeTimerWidgetClass;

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
	// 화면 위쪽 안내 박스에 대기 문구를 띄운다. 이미 떠 있으면 새로 만든다.
	void ShowTrainWaitingMessage(AActor* Interactor);
	// 안내 박스에 열차 진입 문구를 띄운다. 박스가 없으면 만들어서 띄운다.
	void ShowTrainReadyMessage(AActor* Interactor = nullptr);
	UMetropiaEscapeTimerWidget* CreateEscapeTimer(AActor* Interactor);
	void RemoveEscapeTimer();

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaEscapeTimerWidget> EscapeTimerWidget;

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
