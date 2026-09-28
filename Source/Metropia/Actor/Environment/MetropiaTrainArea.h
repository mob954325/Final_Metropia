///스크린도어 앞의 오브젝트가 존재함. 해당 오브젝트 위에 F키를 꾹 눌러 지하철을 호출할 수 있음.
/// 오브젝트 위에 [F]키로, 상호작용 키가 출력되어야함.
/// 1초 정도 F키를 꾹 누르면 지하철이 곧 들어온다는 안내방송 사운드가 출력됨.
/// 이 때, 몬스터가 출현하여 지하철이 들어오는 일정시간동안 몬스터 웨이브를 상대해야함.
/// 
/// 지하철 입장
/// 몬스터 웨이브 종료 조건 : 몬스터 전부 제거
/// 몬스터 웨이브 종료되면, 지하철이 지정된 위치로 입장.
/// 지하철이 들어올 때 조명 연출, 카메라 셰이크, 사운드 연출 필요. 조명연출은 지하철 앞에 이미 조명이 달려있으며 그것이 깜빡이면 됨.
/// 이후 들어오면 지하철 문이 열리고, 플레이어가 탑승할 때까지 열린 상태를 유지함.
/// 
/// 지하철 플레이어 탑승
/// 플레이어가 지하철에 탑승하여 트리거에 접촉하면 문이 닫히고 지하철이 출발함.
/// 문이 닫힐 때 문 닫히는 사운드 필요. 
/// 
/// 카메라를 통해 지하철이 출발하는 느낌이 나야함. 이를 위한 2가지 방법 중 구현이 쉬운 것으로 택 1. 
/// 지하철이 직접 앞으로 움직임
/// 탑승한 직전 맵이 뒤로 움직여서 이동하는 듯한 착시를 줌
/// 이후 지하철에는 창밖으로 조명이 스쳐지나가는 연출 / 지하철 사운드 / 덜컹이는 카메라 셰이크 의 연출이 Loop되어야함.
/// 
/// 지하철 운행중 (해당 기능 구현이 어려울 경우 지하철 승하차 연출 우선으로 작업해주세요)
/// 특정 위치에 도달하면 몬스터 웨이브가 출몰.
/// 천장을 통해 몬스터가 쏟아졌다는 설정으로, 몬스터 출몰시 조명 On / 충격 사운드 / 카메라쉐이크 가 필요함.
/// 샷건 or 라이플총기가 들어있는 상자가 지하철 내부에 배치되어있음
/// 몬스터 웨이브를 잡는 전투 공간으로 지하철 일부 칸을 연출.
/// 해당 몬스터 웨이브를 잡으면 지하철이 다음 역에 도착하는 연출 시작.
/// 
/// 지하철 플레이어 하차
/// 지하철이 움직여 다음 역의 플랫폼에 도착.
/// 지하철이 플랫폼에 진입할 때 조명 연출, 카메라 셰이크, 사운드 연출 필요. 조명연출은 플랫폼에 달아 놓을 예정이며 가장자리 스크린도어에 달린 조명이 깜빡이면 됨.
/// 지하철이 들어오는 속도가 그래프 형식으로 조절되면 Best 
/// (서서히 감속하는 연출이 필요)
/// 지하철 정지 후, 문이 열림. 
/// 이후 플레이어가 다음 맵의 트리거 포인트에 접촉하면 문이 닫힘.
/// 문이 닫힐 때 문 닫히는 사운드 필요. 
/// 
/// 지하철 퇴장
/// 문이 닫힌 이후, 지하철이 기존 역을 떠나는 연출. 위의 지하철 출발 연출과 동일한 연출 사용.
///


#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Metropia/Actor/BattleBoard/MetropiaCorridorBase.h"
#include "MetropiaTrainArea.generated.h"

class UArrowComponent;
class AMetropiaEnemySpawnerActor;
class AMetropiaTrainTrailActor;
class UTimelineComponent;
enum class EMetropiaSoundCategory : uint8;
class AActor;
class USplineComponent;
class UCameraShakeBase;

UENUM(BlueprintType)
enum class ETrainAreaMeshToHide : uint8
{
	MeshA UMETA(DisplayName = "Mesh A"),
	MeshB UMETA(DisplayName = "Mesh B")
};

UENUM(BlueprintType)
enum class ETrainPositionState : uint8
{	
	None UMETA(DisplayName = "None"),
	Start UMETA(DisplayName = "Start"),
	EnemySpawn UMETA(DisplayName = "EnemySpawn"),
	End UMETA(DisplayName = "End")
};

/**
 * @brief 진입 시 메쉬가 하나 꺼지게 할 수 있고 스플라인 컴포넌트를 통해 양쪽 라이트가 움직이는 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaTrainArea : public AMetropiaCorridorBase
{
	GENERATED_BODY()

public:
	AMetropiaTrainArea();

	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable)
	void MoveToStartPoint();
	
	UFUNCTION(BlueprintCallable)
	void MoveToButtonPoint();
	
	UFUNCTION(BlueprintCallable)
	void MoveToEnemySpawnPoint(); 
	
	UFUNCTION(BlueprintCallable)
	void MoveToEndPoint(); 
	
	UFUNCTION(BlueprintImplementableEvent)
	void PlayEntryDoorOpen(bool bIsReverse);

	UFUNCTION(BlueprintImplementableEvent)
	void PlayExitDoorOpen(bool bIsReverse);
	
	// 타임라인 끝날 때 실행할 함수
	UFUNCTION()
	void OnMoveTimelineFinished();
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea")
	FName SoundID; 

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea")
	EMetropiaSoundCategory SoundType;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea")
	bool bIsIgnoreSpawnerArea = false; // 적 스폰 무시할 건지 설정 변수	
	
private:
	void PlaySound();
	void StopSound();
	
	FName GetMeshTagToHide() const;
	void UpdateMeshVisibility(bool bShouldHide);
	void UpdateShowOnTriggerMeshVisibility(bool bShouldShow);
	void MoveLightAlongSpline(AActor* LightActor, USplineComponent* LightSpline, const FRuntimeFloatCurve& MoveSpeedCurve,
							  float ElapsedTime, float& CurrentDistance, float DeltaTime);
	void UpdateEffectOnMove(float DeltaTime);

	UFUNCTION()
	void OnMoveSplineTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UFUNCTION()
	void OnMoveTimelineUpdate(float Alpha);
	
	UFUNCTION(BlueprintCallable, meta = (AllowPrivateAccess = "true"))
	void MoveTo(const FVector& TargetLocation);

	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Move", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", Units = "cm/s"))
	// float moveSpeed = 600.0f;
	
	void ResetLightElapsedValue();

	bool bIsMoveToEnemySpawnArea = false; // 적 스폰 지점으로 이동하는지 확인
	bool bIsMovingAlongSpline = false;    // 빛이 움직이는지 확인 (true면 움직이고, false면 서서히 멈춤)
	bool bIsPlaySound = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Mesh", meta = (AllowPrivateAccess = "true"))
	ETrainAreaMeshToHide meshToHide = ETrainAreaMeshToHide::MeshA;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USplineComponent> lightSplineA; // 빛 1

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USplineComponent> lightSplineB; // 빛 2
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USplineComponent> moveSpline;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> moveSplineTriggerBox; // 열차 중간에 있을 이동 트리거

	// 레벨에 배치된 별도의 라이트 액터를 TrainArea 인스턴스에서 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AActor> lightActorA;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AActor> lightActorB;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	FRuntimeFloatCurve lightMoveStartSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	FRuntimeFloatCurve lightMoveEndSpeed;

	bool bWasOverlappingCharacter = false;
	float lightMoveElapsedTime = 0.0f;
	float currentLightDistanceA = 0.0f;
	float currentLightDistanceB = 0.0f;
	
	// 적 스포너
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AMetropiaEnemySpawnerActor> EnemySpawner;
	
    // 해당 열차가 사용할 철도 	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AMetropiaTrainTrailActor> TargetTrail;
	
	// 이동에 사용할 타임라인
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Timeline", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTimelineComponent> MoveTimelineComponent;
	
	// 시간 커브 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Timeline", meta=(AllowPrivateAccess = "true"))
	TObjectPtr<UCurveFloat> MoveCurve;
	
	FVector MoveStartLocation;	// 이동 시작 위치
	FVector MoveTargetLocation; // 이동 도착 위치
	
	ETrainPositionState TrainPositionState = ETrainPositionState::None;
	
	bool bIsCallEndEvent = false;
	
	// 이동 기점 기준점
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea", meta=(AllowPrivateAccess = "true"))
	TObjectPtr<UArrowComponent> AnchorMovePointComponent;
	
	// 바로 EndPoint 이동 할 때 사용 ======================================
	UFUNCTION()
	void OnWaitMoveToPointTimerEnd();
	
	// 스폰 지점에서 대기하는 타이머 (타이머 호출하면 EndPoint로 이동)
	FTimerHandle WaitMoveToEndPointTimer;
	
	// OnWaitMoveToPointTimerEnd 함수 호출 지연 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea", meta = (AllowPrivateAccess = "true"))
	float MoveToEndPointDelay = 2.f;


public:
	void PlayTrainSound(FName SoundId);
	void PlayCameraShake(TSubclassOf<UCameraShakeBase> CameraShakeClass);
	void StartTrainRideCameraShake();
	void StopTrainRideCameraShake();
	TWeakObjectPtr<UCameraShakeBase> ActiveTrainRideCameraShake;
	
	// 열차 출발 할 때 소리 ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName TrainDepartureSoundID;

	// 문 닫을 때 소리 ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName TrainDoorCloseSoundID;

	// 문 열을 때 소리 ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName TrainDoorOpenSoundID;

	// 적 스폰 시 소리 ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName CeilingCollapseSoundID;

	// 열차 진입 시 카메라 쉐이크
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Camera Shake")
	TSubclassOf<UCameraShakeBase> TrainEnterCameraShakeClass;
	
	// 열차 출발 시 카메라 쉐이크
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Camera Shake")
	TSubclassOf<UCameraShakeBase> TrainDepartureCameraShakeClass; // 출발

	// 열차 이동 시 루프 카메라 쉐이크
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Camera Shake")
	TSubclassOf<UCameraShakeBase> TrainRideLoopCameraShakeClass;

	// 적 스폰 시 카메라 쉐이크 
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Camera Shake")
	TSubclassOf<UCameraShakeBase> CeilingCollapseCameraShakeClass;
};
