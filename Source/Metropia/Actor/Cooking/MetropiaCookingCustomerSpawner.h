/*
* [260922] 손님 스폰 시작 시 지속 시간을 전달하는 델리게이트 추가
* @date 2026-09-22
* [261005] 재고로 만들 수 있는 주문만 손님에게 배정하도록 주문 선택 조건 추가
* [261006] 영업 종료 시점을 알리는 OnCustomerSpawnEndSignature 델리게이트 추가
*          가이드 위젯 추가
* [261013] 에디터 PIE 테스트용 bSkipFirstVisitRestriction 디버그 플래그 추가
* [261013] 영업 라운드 중 A/D 이동에 쓸 MoveStopPoints 추가
* [261014] 손님 스폰 간격을 랜덤으로 조절하는 SpawnDelayMin/SpawnDelayMax, bSpawnFirstCustomerImmediately 추가
* [261019] 두 번째 손님 클래스 SecondCustomerClass와 스폰 확률 SecondCustomerSpawnChance 추가
*/

#pragma once

#include "CoreMinimal.h"
#include "MetropiaCookingOrderType.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaCookingCustomerSpawner.generated.h"

class UWidgetComponent;
class AMetropiaTrainTrailActor;
class UMetropiaCookingResultWidget;
class USplineComponent;
class USphereComponent;
class ATargetPoint;
class ABlockingVolume;
class AMeropiaCookingCustomerTableActor;
class AMetropiaCookingCustomerCharacter;
class UMeropiaCookingIngredientStockSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCustomerSpawnStartSignature, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCustomerSpawnEndSignature);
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

	UPROPERTY(BlueprintAssignable, Category="Cooking|Spawner")
	FOnCustomerSpawnStartSignature OnCustomerSpawnStartSignature;

	// 영업 종료(결과 정산) 시점에 호출된다.
	UPROPERTY(BlueprintAssignable, Category="Cooking|Spawner")
	FOnCustomerSpawnEndSignature OnCustomerSpawnEndSignature;

	// 영업 라운드가 진행되는 동안 통로를 막을 볼륨을 레벨에서 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cooking|Blocking")
	TObjectPtr<ABlockingVolume> RoundBlockingVolume;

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

	// true면 영업 시작 즉시 첫 손님을 스폰하고, false면 첫 손님도 랜덤 딜레이 후에 스폰한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	bool bSpawnFirstCustomerImmediately = true;

	// 손님 사이 스폰 딜레이(초)의 최솟값. 스폰 때마다 [SpawnDelayMin, SpawnDelayMax] 사이에서 랜덤으로 정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMin = 2.0f;

	// 손님 사이 스폰 딜레이(초)의 최댓값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner", meta=(ClampMin="0.0", Units="s"))
	float SpawnDelayMax = 5.0f;

	// 에디터 PIE에서 바로 장사를 테스트하기 위한 디버그용. 첫 방문 튜토리얼 제한을 건너뛴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Debug")
	bool bSkipFirstVisitRestriction = false;

private:
	// 자동화 테스트에서 실제 퇴장 지점 선택과 손님 생성 흐름에 접근한다.
	friend class FMetropiaCookingCustomerEndPointFallbackTest;
	friend class FMetropiaCookingCustomerRandomEndPointTest;
	friend class FMetropiaCookingCustomerSpawnEndPointTest;
	
	void SpawnNextCustomer();
	void ScheduleNextSpawn();
	// [SpawnDelayMin, SpawnDelayMax] 사이의 랜덤 스폰 딜레이(초). 0초 타이머는 등록되지 않으므로 항상 0보다 크다.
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
	// 라운드 시작/종료를 플레이어 컨트롤러에 알려 A/D 레인 이동을 켜고 끈다.
	void NotifyLaneMove(bool bBegin);

	UFUNCTION()
	void OnCustomerDestroyed(AMetropiaCookingCustomerCharacter* character);
	
	AMeropiaCookingCustomerTableActor* FindEmptyTable() const;
	
	// 결과 위젯 내용을 설정하고 보여주는 함수
	UFUNCTION()
	void ShowResultWidget();
	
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
	FTimerHandle SpawnDelayTimerHandle;
	FTimerHandle SpawnEndTimer; // 스폰 종료 타이머
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Time", meta=(AllowPrivateAccess=true))
	float SpawnDuration = 60.0f;
	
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
	
		
	// 가이드 위젯 표시
	void SetActiveGuideWidget(bool bActive);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Cooking|UI", meta=(AllowPrivateAccess=true))
	TObjectPtr<UWidgetComponent> GuideWidgetComponent;
	
	UPROPERTY()
	bool bIsActiveInteract = true;
	
	// 사운드 
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Audio", meta=(AllowPrivateAccess=true))
	FName InteractSoundID = NAME_None;
};
