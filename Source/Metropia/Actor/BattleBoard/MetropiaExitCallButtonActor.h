/*
* [261006] 엘리베이터 호출 경고와 탈출 준비 안내 문구 및 효과 행 설정 추가
* [261006] 안내 문구 직접 보유를 문구 DT RowName 지정으로 변경
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaExitCallButtonActor.generated.h"

class ALevelSequenceActor;
class ULevelSequencePlayer;
class AMetropiaEnemySpawnerActor;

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
	AMetropiaExitCallButtonActor();

	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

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

	// 문구 DT(DT_InteractionNoticeTexts)에서 탈출 준비 문구를 찾을 RowName
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName ExitReadyTextRow = TEXT("ExitReady");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Exit|Notice")
	FName ExitReadyEffectRow = TEXT("Ready");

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
	void BindWaveSpawner();
	void UnbindWaveSpawner();

	// 호출 도중 프로퍼티가 바뀌어도 시작한 웨이브와 완료 조건을 유지한다.
	UPROPERTY(Transient)
	TObjectPtr<AMetropiaEnemySpawnerActor> BoundWaveSpawner;

	EMetropiaExitCompletionCondition ActiveCompletionCondition = EMetropiaExitCompletionCondition::TimeElapsedOrAllEnemiesDead;
	bool bCallFailed = false;
	FTimerHandle ExitOpenTimerHandle;
};
