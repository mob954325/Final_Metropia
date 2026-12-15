/*
* [261103] 추가 목표 연출(벽 교체) 처리 시 소지금을 차감하는 ChargeAdditionalGoalCost 추가
* [261103] 두 번째 방문부터 이번 방문의 영업이 끝나기 전까지 엘리베이터 진입을 막는 RevisitExitBlockingVolume 추가
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
/*
* [260922] 손님 스폰 시작 시 지속 시간을 전달하는 델리게이트 추가
* [261005] 재고로 만들 수 있는 주문만 손님에게 배정하도록 주문 선택 조건 추가
* [261006] 영업 종료 시점을 알리는 OnCustomerSpawnEndSignature 델리게이트 추가
*          가이드 위젯 추가
* [261013] 에디터 PIE 테스트용 bSkipFirstVisitRestriction 디버그 플래그 추가
* [261013] 영업 라운드 중 A/D 이동에 쓸 MoveStopPoints 추가
* [261014] 손님 스폰 간격을 랜덤으로 조절하는 SpawnDelayMin/SpawnDelayMax, bSpawnFirstCustomerImmediately 추가
* [261019] 두 번째 손님 클래스 SecondCustomerClass와 스폰 확률 SecondCustomerSpawnChance 추가
* [261020] 안내 위젯(BP_InteractionActionWidget)에 표시할 키 행 GuideInputAction과 문장 GuideText 추가
* [261020] 첫 영업의 영업 시간/스폰 간격을 따로 정하는 FirstStartTiming(FMetropiaCookingSpawnTiming) 추가
* [261020] Cooking|Time의 SpawnDuration, SpawnStopRemainingSeconds를 Cooking|Spawner 카테고리로 통합, SpawnDuration을 public 영역으로 이동
* [261020] 재료 스포너가 영업 중에만 상호작용하도록 IsRoundActive() 조회 함수 추가
* [261021] 가게 셔터 배열(ShutterActors)과 활성/비활성 함수 추가
* [261021] 영업 후 셔터가 활성화될 때 플레이어를 옮길 ShutterTeleportPoint 추가
* [261021] 레벨 시작 시 셔터가 활성화되면 다음 프레임에 플레이어를 ShutterTeleportPoint로 옮기는 TeleportPlayerToShutterPointNextFrame 추가
* [261021] 결과창의 영업 종료 버튼 후 재생할 레벨 시퀀스(RoundEndSequenceActor, GameSuccessSequenceActor) 추가
* [261021] bSkipFirstVisitRestriction이 켜져 있으면 시작 시 가게 셔터도 비활성화
* [261021] 요리 레벨 첫 방문이 아니면 시작 시 가게 셔터를 비활성화
* [261022] 목표액 도달 시 셔터를 활성화하지 않고 완료 대기(bGameClearPending), 스포너 상호작용 시 GameSuccessSequenceActor 재생
*          (StartGameClearSequence), 연출 종료 후 진행 정보 초기화.
*          게임 완료 위젯은 시퀀스 이벤트가 ShowGameCompletedWidget으로 표시하고, 시퀀스가 없을 때만 코드가 표시
* [261022] 게임 완료 대기 중 안내 문장을 GameClearGuideText("간판달기")로 바꿈(GetActiveGuideText)
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MetropiaCookingOrderType.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaCookingCustomerSpawner.generated.h"

class UMeshComponent;
class UMaterialInterface;
class UQuestInteractionComponent;

// 새 게임에서 시퀀스 적용 전의 머터리얼로 되돌리기 위한 런타임 기록이다.
USTRUCT()
struct FMetropiaGoalMaterialState
{
	GENERATED_BODY()
	UPROPERTY()
	TObjectPtr<UMeshComponent> Mesh;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Material;
	int32 Slot = 0;
};

class UWidgetComponent;
class AMetropiaTrainTrailActor;
class UMetropiaCookingResultWidget;
class USplineComponent;
class USphereComponent;
class ATargetPoint;
class ABlockingVolume;
class ALevelSequenceActor;
class ULevelSequencePlayer;
class AMetropiaCookingShutterActor;
class AMeropiaCookingCustomerTableActor;
class AMetropiaCookingCustomerCharacter;
class UMeropiaCookingIngredientStockSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCustomerSpawnStartSignature, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCustomerSpawnEndSignature);

/**
 * @brief 한 번의 장사에 적용되는 영업 시간과 손님 스폰 간격 묶음
 */
USTRUCT(BlueprintType)
struct FMetropiaCookingSpawnTiming
{
	GENERATED_BODY()

	// 영업 제한 시간(초). 0이면 시작 즉시 영업이 종료된다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDuration = 60.0f;

	// 손님 사이 스폰 딜레이(초)의 최솟값. 스폰 때마다 [SpawnDelayMin, SpawnDelayMax] 사이에서 랜덤으로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMin = 2.0f;

	// 손님 사이 스폰 딜레이(초)의 최댓값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMax = 5.0f;

	// true면 영업 시작 즉시 첫 손님을 스폰하고, false면 첫 손님도 랜덤 딜레이 후에 스폰한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	bool bSpawnFirstCustomerImmediately = true;
};

/**
 * @brief 손님 스폰너 엑터 클래스
 * @author 이성호
 * @details 손님의 스폰 및 제거를 담당하며, 손님 테이블도 참조하고 있다.
 *			손님이 생성 될 때 TArray로 저장하고, Destroy() 호출 시 요소에서 알아서 제거되게 한다.
 */
UCLASS()
class METROPIA_API AMetropiaCookingCustomerSpawner : public AActor, public IMetropiaWorldInteractableInterface 
{
	GENERATED_BODY()
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;
	
	AMetropiaCookingCustomerSpawner();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;
	
	UFUNCTION(BlueprintCallable)
	void StartSpawning();
	
	UFUNCTION(BlueprintCallable)
	void StopSpawning();
	
	UFUNCTION(BlueprintCallable)
	AMetropiaCookingCustomerCharacter* GetCustomerBySplineIndex(int32 index);
	
	UFUNCTION(BlueprintCallable)
	void DespawnAll();

	// 영업 라운드가 진행 중인지 반환한다. 신규 손님 스폰이 멈춘 뒤에도 영업 종료 시점까지 true다.
	UFUNCTION(BlueprintPure, Category="Cooking|Spawner")
	bool IsRoundActive() const { return bRoundActive; }

	UPROPERTY(BlueprintAssignable, Category="Cooking|Spawner")
	FOnCustomerSpawnStartSignature OnCustomerSpawnStartSignature;

	// 영업 종료(결과 정산) 시점에 호출된다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Spawner")
	FOnCustomerSpawnEndSignature OnCustomerSpawnEndSignature;

	// 영업 라운드가 진행되는 동안 통로를 막을 볼륨을 레벨에서 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Blocking")
	TObjectPtr<ABlockingVolume> RoundBlockingVolume;

	// 목표 연출 대기 및 재생 중 엘리베이터 진입을 막는 액터. 충돌 설정이 있는 투명벽을 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Blocking")
	TObjectPtr<AActor> GoalBlockingActor;

	// 요리 레벨 두 번째 방문부터, 이번 방문의 영업이 끝나기 전까지 엘리베이터 진입을 막는 볼륨을 레벨에서 지정한다.
	// 영업이 끝나면(bCookingEndedThisVisit) 풀리고, 첫 방문이나 진행 초기화 후에는 막지 않는다. 충돌 프로필은 유지하고 액터 충돌만 켜고 끈다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Blocking")
	TObjectPtr<ABlockingVolume> RevisitExitBlockingVolume;

	// 영업 중에는 비활성화되고 영업 시작 전/종료 후에는 활성화되는 가게 셔터들을 레벨에서 지정한다.
	// 요리 레벨 첫 방문이 아니면 레벨 시작 시에도 비활성화한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Shutter")
	TArray<TObjectPtr<AMetropiaCookingShutterActor>> ShutterActors;

	// 영업 후 셔터가 활성화될 때 플레이어를 순간이동시킬 지점. 닫힌 셔터와 겹치지 않는 가게 안쪽에 둔다. 비워 두면 이동하지 않는다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Shutter")
	TObjectPtr<ATargetPoint> ShutterTeleportPoint;

	// 지정한 셔터들의 메시 렌더링과 충돌을 함께 켜고 끈다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Shutter")
	void SetShuttersActive(bool bActive);

	// 레벨 시퀀스의 이벤트 트랙에서 바로 연결할 수 있도록 인자 없는 버전을 둔다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Shutter")
	void ActivateShutters();

	UFUNCTION(BlueprintCallable, Category="Cooking|Shutter")
	void DeactivateShutters();

	// 결과창의 영업 종료 버튼을 누른 뒤 재생할 레벨 시퀀스(페이드 인 -> 셔터 활성화 -> 페이드 아웃). 레벨에서 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Sequence")
	TObjectPtr<ALevelSequenceActor> RoundEndSequenceActor;

	// 게임 완료가 확정되어 완료 연출을 기다리는 중인지 반환한다. 이 동안 셔터는 활성화되지 않고 영업도 시작되지 않는다.
	UFUNCTION(BlueprintPure, Category="Cooking|Progress")
	bool IsGameClearPending() const { return bGameClearPending; }

	// 지금 상태에 맞는 안내 문장. 게임 완료 대기 중이면 GameClearGuideText, 아니면 GuideText.
	const FText& GetActiveGuideText() const;

	// 완료 대기 중 스포너와 상호작용하면 GameSuccessSequenceActor를 재생한다. 시퀀스를 재생할 수 없으면 바로 완료를 마무리한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void StartGameClearSequence();

	// 게임 완료 위젯을 표시한다. 완료 연출 시퀀스의 이벤트 트랙에서 원하는 시점에 호출한다.
	// 시퀀스를 재생할 수 없을 때만 코드가 직접 호출한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void ShowGameCompletedWidget();

	// 게임 완료가 확정된 뒤 스포너와 상호작용하면 재생할 레벨 시퀀스. 셔터 활성화 이벤트는 넣지 않고,
	// 게임 완료 위젯은 이벤트 트랙에서 ShowGameCompletedWidget으로 표시한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Sequence")
	TObjectPtr<ALevelSequenceActor> GameSuccessSequenceActor;

	// 추가 금액 목표 연출. 게임 완료와 함께 달성하면 게임 완료 연출보다 먼저 재생한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Sequence")
	TObjectPtr<ALevelSequenceActor> AdditionalGoalSequenceActor;

	UFUNCTION(BlueprintPure, Category="Cooking|Progress")
	bool IsAdditionalGoalPending() const { return bAdditionalGoalPending; }

	// 추가 목표만 달성했을 때도 스포너 상호작용으로 연출을 시작한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void StartPendingGoalSequences();

	// 추가 목표 시퀀스의 머터리얼 트랙에서 최종 값을 읽어 가게에 적용한다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void ApplyAdditionalGoalAppearance();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TArray<FMetropiaCookingOrderDef> CookingOrders;
	
	// 기본 손님 클래스. SecondCustomerClass가 당첨되지 않았을 때 스폰된다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner")
	TSubclassOf<AMetropiaCookingCustomerCharacter> CustomerClass;

	// 두 번째 손님 클래스. 비어 있으면 항상 CustomerClass만 스폰한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner")
	TSubclassOf<AMetropiaCookingCustomerCharacter> SecondCustomerClass;

	// 손님을 스폰할 때 SecondCustomerClass가 선택될 확률 (0.0 ~ 1.0). 0이면 CustomerClass만, 1이면 SecondCustomerClass만 스폰한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float SecondCustomerSpawnChance = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<ATargetPoint> SpawnSceneComponent; // 월드에서 지정한다.
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<ATargetPoint> DespawnSceneComponent; // 유효한 EndPoints가 없을 때 사용할 기존 퇴장 지점
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TArray<TObjectPtr<ATargetPoint>> EndPoints; // 손님마다 랜덤으로 선택할 퇴장 지점들
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TArray<TObjectPtr<AMeropiaCookingCustomerTableActor>> TableActors; // 맵에 배치된 테이블 액터들 -> 월드에서 지정한다.
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<AMetropiaTrainTrailActor> WaitSplineActor; // 대기줄로 사용할 재사용 액터

	// 영업 라운드 중 플레이어가 A/D로 오갈 정차 지점(재료 상자 앞, 도마 앞). 월드에서 지정한다.
	// 컨트롤 로테이션 기준 좌→우로 자동 정렬되므로 순서는 상관없다. 비어 있으면 기존 WASD 이동을 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Movement")
	TArray<TObjectPtr<ATargetPoint>> MoveStopPoints;

	// 방문 횟수와 관계없이 새 게임의 첫 영업에 적용되는 영업 시간/스폰 간격.
	// 던전 복귀 전에 영업을 시작하지 않았다면 복귀 후 첫 영업에도 적용된다.
	// 두 번째 영업부터 아래 SpawnDuration, SpawnDelayMin/Max, bSpawnFirstCustomerImmediately를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	FMetropiaCookingSpawnTiming FirstStartTiming;

	// [두 번째 이후 영업] 영업 제한 시간(초). 첫 영업은 FirstStartTiming.SpawnDuration을 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDuration = 60.0f;

	// [두 번째 이후 영업] true면 영업 시작 즉시 첫 손님을 스폰하고, false면 첫 손님도 랜덤 딜레이 후에 스폰한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	bool bSpawnFirstCustomerImmediately = true;

	// [두 번째 이후 영업] 손님 사이 스폰 딜레이(초)의 최솟값. 스폰 때마다 [SpawnDelayMin, SpawnDelayMax] 사이에서 랜덤으로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMin = 2.0f;

	// [두 번째 이후 영업] 손님 사이 스폰 딜레이(초)의 최댓값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMax = 5.0f;

	// 영업 종료까지 이 시간 이하로 남으면 새 손님을 스폰하지 않는다. 라운드 시작 시 적용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnStopRemainingSeconds = 5.0f;

	// 에디터 PIE에서 바로 장사를 테스트하기 위한 디버그용. 첫 방문 튜토리얼 제한을 건너뛰고, 시작 시 가게 셔터도 비활성화한다.
	// (첫 방문이 아니면 이 플래그와 무관하게 시작 시 셔터가 비활성화된다.)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Debug")
	bool bSkipFirstVisitRestriction = false;

private:
	// 자동화 테스트에서 실제 퇴장 지점 선택과 손님 생성 흐름에 접근한다.
	friend class FMetropiaCookingCustomerEndPointFallbackTest;
	friend class FMetropiaCookingCustomerRandomEndPointTest;
	friend class FMetropiaCookingCustomerSpawnEndPointTest;
	friend class FMetropiaCookingCustomerOrderStockPriorityTest;
	
	void SpawnNextCustomer();
	void ScheduleNextSpawn();
	void HandleSpawnTimeElapsed();
	// 아직 영업을 시작한 적이 없으면 FirstStartTiming, 아니면(진행 정보가 없을 때 포함) 기존 필드 값을 고른다.
	FMetropiaCookingSpawnTiming GetActiveTiming() const;
	// 현재 적용 중인 [SpawnDelayMin, SpawnDelayMax] 사이의 랜덤 스폰 딜레이(초). 0초 타이머는 등록되지 않으므로 항상 0보다 크다.
	float GetRandomSpawnDelay() const;
	// SecondCustomerSpawnChance에 따라 이번에 스폰할 손님 클래스를 고른다. 둘 중 하나만 설정돼 있으면 그 클래스를 쓴다.
	TSubclassOf<AMetropiaCookingCustomerCharacter> PickRandomCustomerClass() const;
	bool TryGetRandomOrder(FMetropiaCookingOrderDef& OutOrder) const;
	// 대기 중인 손님들이 아직 서빙받지 못한 주문들이 요구하는 재고 합계
	TMap<EMeropiaCookingIngredientType, int32> CollectOutstandingStockDemand() const;
	// 이미 배정된 주문의 수요에 이 주문의 수요까지 더해도 재고로 만들 수 있는지 확인한다.
	static bool CanFulfillOrder(const FMetropiaCookingOrderDef& Order,
		const TMap<EMeropiaCookingIngredientType, int32>& OutstandingDemand,
		const UMeropiaCookingIngredientStockSubsystem* StockSubsystem);
	ATargetPoint* GetRandomEndPoint() const;
	void ClearTable();
	void ClearScores();
	void SetRoundBlockingEnabled(bool bEnabled);
	void UpdateGoalBlocking();
	// 두 번째 방문 이후이고 이번 방문의 영업이 끝나지 않았다면 RevisitExitBlockingVolume의 충돌을 켜고, 아니면 끈다.
	void UpdateRevisitExitBlocking();
	// 라운드 시작/종료를 플레이어 컨트롤러에 알려 A/D 레인 이동을 켜고 끈다.
	void NotifyLaneMove(bool bBegin);

	UFUNCTION()
	void OnCustomerDestroyed(AMetropiaCookingCustomerCharacter* character);
	
	AMeropiaCookingCustomerTableActor* FindEmptyTable() const;
	
	// 결과 위젯 내용을 설정하고 보여주는 함수
	UFUNCTION()
	void ShowResultWidget();

	// 결과창의 영업 종료 버튼 클릭 시 호출된다. 게임 완료면 셔터를 활성화하지 않고 완료 대기 상태로 두며,
	// 아니면 종료 연출 시퀀스를 재생하고 없으면 바로 마무리한다.
	UFUNCTION()
	void HandleResultExit(bool bGameCompleted, int32 TotalMoney);

	// 종료/완료 연출 시퀀스의 종료/중단 시 호출된다. 중복 호출은 무시한다.
	UFUNCTION()
	void HandleExitSequenceFinished();

	// 지정한 시퀀스를 처음부터 재생한다. 재생할 수 없는 시퀀스(미지정, 이미 재생 중 등)면 false를 반환한다.
	bool PlayExitSequence(ALevelSequenceActor* SequenceActor);

	// 연출이 끝났을 때 마무리한다. 완료 대기 중이었다면 진행 정보를 초기화하고 완료 대기를 해제한다.
	void FinishBusinessExit();

	// 결과 위젯을 반환한다. 아직 없으면 화면에 올리지 않고 만든다. 로컬 플레이어나 위젯 클래스가 없으면 nullptr.
	UMetropiaCookingResultWidget* GetOrCreateResultWidget();
	void StopExitSequence();
	void PlayNextExitSequence();
	void MarkAdditionalGoalProcessed();
	// 벽 교체 비용으로 소지금에서 AdditionalTargetMoney를 차감한다. 잔액이 부족하면 0원까지만 차감한다.
	void ChargeAdditionalGoalCost();
	UFUNCTION()
	void RestoreGoalProgress();
	UFUNCTION()
	void HandleProgressReset();
	void CacheAdditionalGoalMaterials();
	UPROPERTY(Transient)
	TArray<FMetropiaGoalMaterialState> OriginalGoalMaterials;

	enum class EExitSequenceStep : uint8
	{
		AdditionalGoal,
		RoundEnd,
		GameSuccess
	};
	TArray<EExitSequenceStep> PendingExitSequenceSteps;
	bool bAdditionalGoalPending = false;
	bool bAdditionalGoalSequencePlaying = false;

	// 플레이어를 ShutterTeleportPoint 위치로 옮긴다. 회전은 유지하고 이동 속도는 지운다.
	void TeleportPlayerToShutterPoint();

	// 다음 프레임에 TeleportPlayerToShutterPoint를 실행한다. 레벨 시작 시 플레이어 폰이 아직 없을 수 있어 BeginPlay에서 쓴다.
	// 그 사이 영업이 시작되었다면(셔터가 이미 꺼졌다면) 옮기지 않는다.
	void TeleportPlayerToShutterPointNextFrame();

	// 스폰 타이머 종료 시 호출될 함수
	UFUNCTION()
	void HandleOnSpawnEnd();	
	
	bool FillTable();
	void MoveUp(int emptyIndex);
	bool IsSpawnPossible() const;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(AllowPrivateAccess=true))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Trigger", meta=(AllowPrivateAccess=true))
	TObjectPtr<USphereComponent> TriggerSphere; // 인터렉션에 사용할 트리거 구
	
	// 스폰 ==================================================================================================
	UPROPERTY()
	TArray<AMetropiaCookingCustomerCharacter*> SpawnedCustomers;
	// 첫 영업 시작을 기록한 뒤에도 이번 영업의 스폰 간격은 시작 때 선택한 값을 유지한다.
	FMetropiaCookingSpawnTiming ActiveSpawnTiming;
	FTimerHandle SpawnDelayTimerHandle;
	FTimerHandle SpawnEndTimer; // 스폰 종료 타이머
	FTimerHandle SpawnStopTimer; // 신규 손님 스폰만 중단하는 타이머
	bool bSpawnTimeElapsed = false;
	
	bool bSpawningActive = false;	
	int LastWaitLineIndex = 0; // 대기줄 마지막 위치
	
	// 결과 ==================================================================================================
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|UI",
	meta=(AllowPrivateAccess=true))
	TSubclassOf<UMetropiaCookingResultWidget> ResultWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaCookingResultWidget> ResultWidget;

	int32 RoundSpawnCount = 0;
	int32 RoundStartScore = 0;
	int32 RoundStartMoney = 0;
	bool bRoundActive = false; // 스폰이 일시 중단되어도 종료 시간까지 상호작용을 차단한다.

	// 이번 레벨 방문에서 영업이 끝났으면 true. 다시 장사를 시작할 수 없다. 저장하지 않으므로 레벨에 다시 들어오면 풀린다.
	bool bCookingEndedThisVisit = false;

	// 영업 종료 버튼 후 시퀀스가 재생되는 동안 true. 결과창이 닫혀도 새 영업을 시작하지 못하게 막는다.
	bool bExitSequencePlaying = false;

	// 영업을 시작하면 켜지고, 영업 후 첫 셔터 활성화에서 플레이어를 순간이동시키며 꺼진다.
	// 레벨 시작 시의 초기 활성화나 같은 영업의 중복 활성화(안전망)에서는 이동하지 않게 한다.
	bool bShutterTeleportPending = false;

	// 게임 완료가 확정(UMetropiaGameProgressSubsystem::IsGameCompleted)되고 완료 연출을 아직 보지 않았으면 true.
	// 레벨 시작 시에도 진행 정보에서 복원한다.
	bool bGameClearPending = false;

	// 재생 중인 종료 시퀀스 플레이어. 참조 프로퍼티가 바뀌어도 같은 플레이어를 정리하도록 보관한다.
	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> ActiveExitSequencePlayer;

		
	// 가이드 위젯 표시
	void SetActiveGuideWidget(bool bActive);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Cooking|UI", meta=(AllowPrivateAccess=true))
	TObjectPtr<UWidgetComponent> GuideWidgetComponent;

	// 안내 위젯(BP_InteractionActionWidget)에 표시할 키의 입력 액션 행과 문장
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Cooking|UI",
		meta=(AllowPrivateAccess=true, RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle GuideInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Cooking|UI", meta=(AllowPrivateAccess=true))
	FText GuideText;

	// 게임 완료 대기 중(bGameClearPending) 안내 위젯에 표시할 문장. 이때의 상호작용은 완료 연출(간판달기)이다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Cooking|UI", meta=(AllowPrivateAccess=true))
	FText GameClearGuideText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|UI", meta=(AllowPrivateAccess=true))
	FText AdditionalGoalGuideText;

	// 안내 위젯에 키와 문장을 전달한다. WidgetClass가 BP_InteractionActionWidget 계열이 아니면 아무것도 하지 않는다.
	// 문장은 게임 완료 대기 여부에 따라 달라지므로 그 상태가 바뀔 때마다 다시 호출한다.
	void ApplyGuideContent();

	UPROPERTY()
	bool bIsActiveInteract = true;
	
	// 사운드 
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Audio", meta=(AllowPrivateAccess=true))
	FName InteractSoundID = NAME_None;
};
