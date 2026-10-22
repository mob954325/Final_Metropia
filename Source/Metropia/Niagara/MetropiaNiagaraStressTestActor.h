#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "MetropiaNiagaraStressTestActor.generated.h"

class UNiagaraComponent;
class USceneComponent;
class UMetropiaNiagaraDataAsset;

UENUM(BlueprintType)
enum class EMetropiaNiagaraStressPath : uint8
{
	// 실제 게임이 쓰는 경로. 서브시스템 -> SpawnSystem*(풀링 없음)
	Subsystem,
	// 비교용. 같은 시스템을 AutoRelease 풀링으로 직접 스폰한다.
	PooledAutoRelease
};

UENUM(BlueprintType)
enum class EMetropiaNiagaraStressAttach : uint8
{
	AtLocation,
	Attached,
	// 번갈아 사용
	Both
};

/**
 * @brief 나이아가라 생성/파괴를 반복해서 메모리 증가를 관찰하는 개발용 테스트 액터
 * @details 개발자 폴더의 L_NiagaraStressTest 레벨에 놓아 쓴다. 게임 로직에는 쓰지 않는다.
 *			DA_MeropiaNiagara에 등록된 태그를 순서대로 UMetropiaNiagaraSubsystem으로 스폰/파괴하며
 *			프로세스 메모리, UNiagaraComponent 개수, 수명이 지난 컴포넌트 수를 주기적으로 기록한다.
 *			결과는 화면, 로그(LogMetropiaNiagaraStress), Saved/NiagaraStress/*.csv에 남는다.
 *
 *			누수와 "아직 GC 안 된 쓰레기"를 가르는 방법:
 *			ForceGCInterval을 0으로 두고 늘어나는지 보고, 멈춘 뒤 GC 후 수치가 처음으로 돌아오는지 본다.
 *			돌아오면 누수가 아니라 GC 지연이고, 안 돌아오면 어딘가가 참조를 쥐고 있는 것이다.
 */
UCLASS()
class METROPIA_API AMetropiaNiagaraStressTestActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaNiagaraStressTestActor();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, CallInEditor, Category="Stress")
	void StartStress();

	// 스폰을 멈추고 남은 루프 이펙트를 정리한 뒤 DrainSeconds 후 GC를 돌려 최종 수치를 기록한다.
	UFUNCTION(BlueprintCallable, CallInEditor, Category="Stress")
	void StopStress();

	// 기준 메모리/카운터를 지금 시점으로 다시 잡는다.
	UFUNCTION(BlueprintCallable, CallInEditor, Category="Stress")
	void ResetBaseline();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="Stress")
	void ForceGC();

	// 콘솔 명령(Metropia.NiagaraStress ...)에서 쓰는 설정 변경 진입점. 처리했으면 true.
	bool ApplyConsoleCommand(const TArray<FString>& Args);

	// 월드에서 첫 번째 스트레스 액터를 찾는다.
	static AMetropiaNiagaraStressTestActor* FindInWorld(const UWorld* World);

	// 매 초 몇 개를 스폰할지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress", meta=(ClampMin="0.1"))
	float SpawnsPerSecond = 30.f;

	// 0이면 Stop 전까지 계속. 양수면 그 시간(초) 뒤 자동 Stop
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress", meta=(ClampMin="0.0"))
	float DurationSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress")
	EMetropiaNiagaraStressPath SpawnPath = EMetropiaNiagaraStressPath::Subsystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress")
	EMetropiaNiagaraStressAttach AttachMode = EMetropiaNiagaraStressAttach::Both;

	// 비어 있으면 DA_MeropiaNiagara에 등록된 모든 태그를 순서대로 돈다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress")
	TArray<FGameplayTag> TagsOverride;

	// 스폰 위치가 퍼지는 반경(cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stress", meta=(ClampMin="0.0"))
	float SpawnRadius = 500.f;

	// bAutoDestroy가 꺼진 루프성 시스템을 몇 초 뒤에 끌지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loop")
	float LoopLifetime = 1.5f;

	// 루프성 시스템을 끌 때 Deactivate 뒤에 DestroyComponent까지 할지.
	// 끄면 BulletRain/RollFx처럼 "Deactivate만 하고 컴포넌트는 그대로 두는" 사용 패턴을 재현한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loop")
	bool bDestroyLoopComponents = true;

	// 이 시간(초)보다 오래 살아 있는 컴포넌트는 "수명 초과"로 센다. 누수 후보.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report", meta=(ClampMin="1.0"))
	float StaleSeconds = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report", meta=(ClampMin="0.2"))
	float ReportInterval = 2.f;

	// 0이면 GC를 강제하지 않는다. 양수면 그 주기(초)로 강제 GC
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report", meta=(ClampMin="0.0"))
	float ForceGCInterval = 0.f;

	// Stop 후 남은 이펙트가 끝나길 기다린 뒤 GC를 돌려 최종 수치를 찍는 대기 시간(초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report", meta=(ClampMin="0.0"))
	float DrainSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report")
	bool bShowOnScreen = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Report")
	bool bWriteCsv = true;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EState : uint8 { Idle, Running, Draining, Settling };

	struct FTrackedComponent
	{
		TWeakObjectPtr<UNiagaraComponent> Component;
		double SpawnTime = 0.0;
		// 시스템 엔트리의 bAutoDestroy가 꺼져 있어 우리가 직접 꺼야 하는 것
		bool bNeedsManualStop = false;
		bool bStopped = false;
	};

	void RebuildTagList();
	void SpawnOne();
	void TickTracked(double Now);
	void FinishLoops();
	void Report(double Now);
	void FinalizeDrain();
	void WriteCsvRow(const FString& Row) const;
	void OpenCsv();
	void CountNiagaraObjects(int32& OutValid, int32& OutTotal) const;
	double GetUsedPhysicalMB() const;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Root;

	// 부착 스폰의 대상. 계속 움직여서 부착 컴포넌트가 따라 도는 경로를 쓴다.
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Mover;

	TArray<FGameplayTag> TagList;
	TArray<FTrackedComponent> Tracked;

	EState State = EState::Idle;
	int32 NextTagIndex = 0;
	int32 SpawnSerial = 0;
	float SpawnAccumulator = 0.f;

	double RunStartTime = 0.0;
	double DrainStartTime = 0.0;
	double LastReportTime = 0.0;
	double LastGCTime = 0.0;

	int64 TotalSpawned = 0;
	int64 TotalFailed = 0;
	int64 TotalManualStopped = 0;

	double BaselineMemMB = 0.0;
	int32 BaselineNiagaraTotal = 0;
	double PeakMemMB = 0.0;
	double MemAtLastReport = 0.0;

	FString CsvPath;
};
