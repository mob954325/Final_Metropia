/*
* [261104] 탈출 호출기 알림의 추가 화면 오프셋을 디테일 창에 노출
* @date 2026-11-04
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
* [261023] 탈출 타이머·호출 경고 알림을 끄는 bUseTimerAndWarningWidgets 추가
* [261023] 탈출 준비 알림을 따로 끄는 bUseExitReadyNotice 추가, 결과 위젯 플래그는 엘리베이터로 이동
*/
// @date 2026-10-23
/*
* [261014] 디자이너 컴포넌트를 갖춘 위젯 블루프린트 지정 필수로 변경
* @date 2026-10-14
* [261013] 호출 성공·도착·실패에 탈출 타이머 위젯 연결 및 실제 남은 시간 조회 추가
* @date 2026-10-13
* [261006] 엘리베이터 호출 경고와 탈출 준비 안내 문구 및 효과 행 설정 추가
* [261006] 안내 문구 직접 보유를 문구 DT RowName 지정으로 변경
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaExitCallButtonActor.generated.h"

class UQuestInteractionComponent;

class ALevelSequenceActor;
class ULevelSequencePlayer;
class AMetropiaEnemySpawnerActor;
class UMetropiaEscapeTimerWidget;

UENUM(BlueprintType)
enum class EMetropiaExitCompletionCondition : uint8
{
	TimeElapsed,
	AllEnemiesDead,
	TimeElapsedOrAllEnemiesDead
};

// 탈출 호출과 웨이브 완료 조건을 관리하며 문 연출은 블루프린트에서 구현한다.
UCLASS()
class METROPIA_API AMetropiaExitCallButtonActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMetropiaExitCallButtonActor();

	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

	UFUNCTION(BlueprintPure, Category="Exit|Timer")
	double GetExitCallRemainingTime() const;

	UFUNCTION(BlueprintPure, Category="Exit|Timer")
	bool HasExitCallTimeLimit() const;

	// [261013 이전 방식] 비어 있으면 기본 C++ 위젯을 사용한다. 블루프린트에서 폰트와 리소스를 변경할 수 있다.
	// [261014] 디자이너에서 배치한 BindWidget 컴포넌트를 가진 WBP를 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Exit|Timer")
	TSubclassOf<UMetropiaEscapeTimerWidget> EscapeTimerWidgetClass;

	// false면 탈출 타이머 위젯과 호출 경고 알림을 표시하지 않는다. 탈출 준비 알림은 bUseExitReadyNotice가 따로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Timer")
	bool bUseTimerAndWarningWidgets = true;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Exit|Wave")
	TObjectPtr<AMetropiaEnemySpawnerActor> WaveSpawner;

	// 레벨에 배치한 대기 연출 시퀀스를 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Exit|Sequence")
	TObjectPtr<ALevelSequenceActor> WaitingSequenceActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Sequence")
	bool bLoopWaitingSequence = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Wave")
	EMetropiaExitCompletionCondition CompletionCondition = EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Wave", meta = (ClampMin = "0.0", Units = "s", EditCondition = "CompletionCondition != EMetropiaExitCompletionCondition::AllEnemiesDead"))
	float ExitOpenDelay = 30.f;

	// 문구 DT(DT_InteractionNoticeTexts)에서 호출 경고 문구를 찾을 RowName
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName CallWarningTextRow = TEXT("ExitWarning");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName CallWarningEffectRow = TEXT("Warning");

	// 효과 DT의 ScreenOffset에 더한다. X 양수는 오른쪽, Y 양수는 아래쪽이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice",
		meta=(DisplayName="Notice Screen Offset", ToolTip="효과 DT의 ScreenOffset에 더하는 UMG 화면 오프셋. Y 양수는 아래쪽."))
	FVector2D NoticeScreenOffset = FVector2D(0.f, 50.f);

	// 문구 DT(DT_InteractionNoticeTexts)에서 탈출 준비 문구를 찾을 RowName
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName ExitReadyTextRow = TEXT("ExitReady");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName ExitReadyEffectRow = TEXT("Ready");

	// false면 탈출 준비 알림을 표시하지 않는다. 탈출 타이머 위젯의 도착 표시는 bUseTimerAndWarningWidgets를 따른다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	bool bUseExitReadyNotice = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Exit|State")
	bool bCallStarted = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Exit|State")
	bool bExitReady = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 문 열기 시퀀스를 재생하고, 연출 완료 시 기존 탈출구에 접근할 수 있게 연결한다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Exit")
	void OnExitReady();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exit|Sound", meta = (AllowPrivateAccess = "true"))
	FName InteractionSFXID = NAME_None;

private:
	void ShowEscapeTimer(AActor* Interactor);
	void RemoveEscapeTimer();

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaEscapeTimerWidget> EscapeTimerWidget;

	double ExitCallEndTime = 0.0;

	void StartWaitingSequence();
	void StopWaitingSequence();

	// 시작한 플레이어를 보관하여 참조 프로퍼티가 바뀌어도 같은 연출을 정리한다.
	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> ActiveWaitingSequencePlayer;

	UFUNCTION()
	void OnWaveComplete();

	UFUNCTION()
	void OnWaveSpawnFailed(FName Reason);

	void OnExitOpenTimerExpired();
	void CompleteExitCall();
	bool BindWaveSpawner();
	void UnbindWaveSpawner();

	// 호출 도중 프로퍼티가 바뀌어도 시작한 웨이브와 완료 조건을 유지한다.
	UPROPERTY(Transient)
	TObjectPtr<AMetropiaEnemySpawnerActor> BoundWaveSpawner;

	// 호출 시작 시 연결된 전체 웨이브를 보관하여 전멸과 실패를 함께 감시한다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<AMetropiaEnemySpawnerActor>> BoundWaveSpawners;

	EMetropiaExitCompletionCondition ActiveCompletionCondition = EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead;
	bool bCallFailed = false;
	FTimerHandle ExitOpenTimerHandle;
};
