/*
* [261104] 호출 대기 경고는 문구와 효과 DT를 사용하는 화면 고정 알림으로 표시
* @date 2026-11-04
*/
/*
* [261029] 자동 도착 액터(AutoArrival)를 지정하면 호출과 동시에 몬스터 열차를 움직이고, 웨이브와 열차 몬스터를 모두 처치해야 TargetTrain이 도착
* [261029] TargetTrain 도착 시점에 스크린도어를 여는 옵션(bOpenScreenDoorOnArrival) 추가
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
class AMetropiaTrainAutoArrivalActor;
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

	// 지정하면 호출하는 순간 AutoArrival->StartAutoArrival()을 함께 실행한다. (몬스터 열차가 바로 움직이고 열차 안 몬스터가 소환된다.)
	// 이 버튼의 열차(TargetTrain)는 웨이브 전멸과 AutoArrival 몬스터 처치(OnPassengersCleared)를 모두 기다린 뒤 도착한다.
	// AutoArrival의 TargetTrain은 이 버튼의 TargetTrain과 다른 열차여야 한다. 비어 있거나 같으면 경고 후 AutoArrival을 무시한다.
	// 비우면 기존처럼 웨이브 전멸만 기다린다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaTrainAutoArrivalActor> AutoArrival;

	// 호출 후 이 시간(초)이 지나도 AutoArrival 몬스터를 다 처치하지 못하면 처치한 것으로 보고 열차를 부른다.
	// 몬스터가 닿지 못하는 곳에 갇혀 호출이 끝나지 않는 상황을 막는다. 0이면 제한 없이 기다린다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Wave", meta = (ClampMin = "0.0", Units = "s"))
	float PassengerClearTimeout = 0.f;

	// true면 스크린도어를 DoorOpenDelay 타이머가 아니라 TargetTrain이 승강장에 도착해 문이 열리는 순간에 연다. (PlayTrainLight(false) + PlayTrainOpen(false))
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train|Wave")
	bool bOpenScreenDoorOnArrival = false;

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
	// 기존 안내 박스 경로 대신 문구/효과 DT를 사용하는 경고를 화면 상단 중앙에 띄운다.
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
	bool bWaveCompleted = false; // 웨이브와 몬스터 열차 조건이 모두 충족돼 열차를 부르는 절차를 시작했는지
	bool bCallFailed = false;

	// 열차를 부르는 조건. 둘 다 참이 되면 TryCompleteCall이 열차를 부르는 절차를 시작한다.
	bool bWaveCleared = false;
	bool bPassengersCleared = false;

	// AutoArrival이 지정돼 있고 쓸 수 있으면(TargetTrain이 있고 이 버튼의 열차와 다르면) 돌려준다. 아니면 경고 후 nullptr
	AMetropiaTrainAutoArrivalActor* GetUsableAutoArrival();
	void StartPassengerTrain(AMetropiaTrainAutoArrivalActor* PassengerTrain);
	void UnbindAutoArrival();
	void TryCompleteCall();

	UFUNCTION()
	void OnPassengersCleared();

	UFUNCTION()
	void OnPassengerClearTimeout();

	// bOpenScreenDoorOnArrival: TargetTrain 도착 시 스크린도어를 연다.
	UFUNCTION()
	void OnTargetTrainArrived();
	void UnbindTrainArrival();

	UPROPERTY(Transient)
	TObjectPtr<AMetropiaTrainAutoArrivalActor> BoundAutoArrival;

	void DoorSequenceTimerEnd();
	void OnWaveCompleteTimerEnd();

	FTimerHandle WaveCompleteTimerHandle;
	FTimerHandle DoorSequenceTimerHandle;
	FTimerHandle PassengerClearTimerHandle;
};
