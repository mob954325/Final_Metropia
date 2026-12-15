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
class AMeropiaScreenDoorActor;
class AMetropiaEnemySpawnerActor;
class ATargetPoint;
class ATriggerBox;
class UTimelineComponent;
enum class EMetropiaSoundCategory : uint8;
class AActor;
class USplineComponent;
class UCameraShakeBase;
class UMetropiaVisionVignetteComponent;
class UMetropiaTrainWindowBreakComponent;
class UMetropiaTrainWindowEntryComponent;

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

// 열차가 승강장(ButtonPoint)에 정차하고 승차 문이 열린 직후 한 번 호출된다. ( 261029 )
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTrainArrived);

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
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PlayEntryDoorOpen(bool bIsReverse);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void PlayExitDoorOpen(bool bIsReverse);

	// Back 쪽(입장 문) BackCharacterTriggerVolume(부모)에 플레이어가 진입한 뒤 BackEntryDelay초 동안
	// BackExitTriggerVolume에 닿지 않으면 호출된다. (BP에서 입장 문 닫기 등을 구현)
	UFUNCTION(BlueprintImplementableEvent, Category = "TrainArea|Door")
	void OnBackEntryDelayCompleted();

	// Front 쪽(출구 문) FrontCharacterTriggerVolume(부모)에 플레이어가 진입한 뒤 FrontEntryDelay초 동안
	// FrontExitTriggerVolume에 닿지 않으면 호출된다. (BP에서 출구 문 닫기 등을 구현)
	UFUNCTION(BlueprintImplementableEvent, Category = "TrainArea|Door")
	void OnFrontEntryDelayCompleted();

	// 열차가 종점(EndPoint)에 도착한 뒤 플레이어가 하차 문 쪽 Entry 타이머를 만료시키면(하차 완료) 한 번 호출된다.
	// 하차 문의 OnBack/FrontEntryDelayCompleted(문 닫기) 직후에 호출되며, BP에서 Delay 후 MoveTo(FinalTargetPoint) 같은 "내린 뒤 출발" 연출을 구현한다.
	// 정방향 = Front 문, 역방향 = Back 문의 타이머에서 호출된다.
	UFUNCTION(BlueprintImplementableEvent, Category = "TrainArea|Door")
	void OnAlightingDelayCompleted();

	// Back 문 차단 박스(BackDoorBlockVolume)를 플레이어를 막는 콜리전(Pawn Block)으로 전환/해제한다.
	// Back Entry 타이머 만료 시 자동으로 켜지고, Back 문이 열릴 때 꺼진다. (트리거 볼륨은 바꾸지 않는다)
	UFUNCTION(BlueprintCallable, Category = "TrainArea|Door")
	void SetBackDoorBlockEnabled(bool bEnabled);

	// Front 문 차단 박스(FrontDoorBlockVolume)를 플레이어를 막는 콜리전(Pawn Block)으로 전환/해제한다.
	// Front Entry 타이머 만료 시 자동으로 켜지고, Front 문이 열릴 때 꺼진다. (트리거 볼륨은 바꾸지 않는다)
	UFUNCTION(BlueprintCallable, Category = "TrainArea|Door")
	void SetFrontDoorBlockEnabled(bool bEnabled);

	// DepartureKillTriggerBox를 켜서 안에 감지된 모든 적을 사망시킨 뒤 다시 끈다. (서버 전용)
	// 열차 출발(StartDepartureToEnemySpawn) 시 자동 호출된다. 트리거 박스가 지정되지 않았으면 아무 것도 하지 않는다.
	// @return 사망 처리한 적의 수
	UFUNCTION(BlueprintCallable, Category = "TrainArea|Departure")
	int32 KillEnemiesInDepartureTrigger();

	// 플레이어 감지를 켜거나 끈다. (bIgnorePlayerTriggers)
	// 끄면(true) 이미 쌓인 감지 상태와 진행 중이던 문 타이머를 지우고 시야각 제거를 푼다.
	// 다시 켜면(false) 지금 볼륨 안에 있는 플레이어를 다시 반영한다.
	UFUNCTION(BlueprintCallable, Category = "TrainArea|Trigger")
	void SetIgnorePlayerTriggers(bool bIgnore);

	// 타임라인 끝날 때 실행할 함수
	UFUNCTION()
	void OnMoveTimelineFinished();

	// 위치가 열차 내부 점유 볼륨(CheckInsideTriggerVolume) 안인지 판정한다. (충돌 채널 설정과 무관)
	UFUNCTION(BlueprintPure, Category = "TrainArea")
	bool IsLocationInsideTrain(const FVector& Location) const;

	// 승강장(ButtonPoint)에 정차해 승차 문이 열린 직후 호출된다. (자동 도착 액터 등이 하차 시작 신호로 쓴다.)
	UPROPERTY(BlueprintAssignable, Category = "TrainArea|Events")
	FOnTrainArrived OnTrainArrived;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 부모의 Front / Back 트리거(= Entry 볼륨) 오버랩 재정의
	virtual void OnFrontCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
	virtual void OnFrontCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex) override;
	virtual void OnBackCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
	virtual void OnBackCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex) override;

	// 열차 이동 시 실행할 환경음 (반드시 AMB 타입 소리여야한다.)
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName TrainRideAMBSoundID; 
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	float TrainRideAMBFadeInTime = 0.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	float TrainRideAMBFadeOutTime = 0.0f;
	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea")
	bool bIsIgnoreSpawnerArea = false; // 적 스폰 무시할 건지 설정 변수

	// 역방향 운행 여부. (레벨 배치 단계에서 정할 것. 플레이 중 변경 금지)
	// 정방향 : 승차 = Back 문, 하차 = Front 문
	// 역방향 : 승차 = Front 문, 하차 = Back 문
	// 역방향에서는 각 문의 Entry / Exit 볼륨 역할이 서로 바뀐다. (볼륨/문은 정방향 기준으로 배치하고 이 값만 켠다.)
	//   Back 문  : Entry 역할 = BackExitTriggerVolume,  Exit 역할 = BackCharacterTriggerVolume
	//   Front 문 : Entry 역할 = FrontExitTriggerVolume, Exit 역할 = FrontCharacterTriggerVolume
	// 또한 "출발 트리거(승차 문)"와 "도착 시 문 열기/차단 해제 대상"도 방향에 따라 바뀐다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Direction")
	bool bReverseDirection = false;

	// true면 이 열차의 진입/이탈 트리거와 내부 점유 판정, 하차 스크린도어 접촉이 플레이어를 감지하지 못한다.
	// (문 닫기/출발 예약/하차 완료/시야각 제거가 플레이어에 반응하지 않는다. 몬스터 열차처럼 플레이어와 무관하게 움직이는 열차에 켠다.)
	// 감지만 막는다. 플레이어를 열차 바닥에 태우는 동작과 문 차단 박스의 Pawn Block 충돌은 그대로다.
	// 런타임에 바꿀 때는 SetIgnorePlayerTriggers를 쓴다. (이미 쌓인 감지 상태를 정리해 준다.)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Trigger")
	bool bIgnorePlayerTriggers = false;

	// 탑승해서 승차 문이 닫히기 시작하면 플레이어 시야각 반각을 이 값으로 덮어쓴다. 180이면 부채꼴이 없어진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Vision", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float TrainVisionHalfAngle = 180.f;

	// 시야각이 없어지는 데 걸리는 시간 (초). 0이면 즉시.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Vision", meta = (ClampMin = "0.0", Units = "s"))
	float TrainVisionRemoveBlendTime = 0.f;

	// 종점에서 열차 밖으로 나가면 시야각이 원래대로 돌아오는 데 걸리는 시간 (초). 0이면 즉시.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Vision", meta = (ClampMin = "0.0", Units = "s"))
	float TrainVisionRestoreBlendTime = 0.f;

private:
	// 자동화 테스트에서 감지 상태를 직접 검증한다.
	friend class FTrainAreaIgnorePlayerTest;
	friend class FTrainAreaCarryPassengerTest;

	// 열차를 NewLocation으로 옮기면서, 열차 안(또는 열차 바닥에 Base로 걸린) 플레이어 캐릭터를 같은 이동량만큼 함께 옮긴다.
	// 열차는 스윕 없이 순간이동하므로 의자 같은 Pawn 차단 콜리전이 먼저 캡슐과 겹치고, 그 뒤에 캐릭터 이동 컴포넌트가
	// Base 이동량을 스윕으로 따라가면 "의자가 진행 방향 쪽에 있는" 위치에서 겹침 방향 이동이 막혀 캐릭터가 제자리에서 밀린다.
	// 그래서 열차와 승객을 같은 순간에 스윕 없이 같이 옮기고, 캐릭터 이동 컴포넌트가 같은 이동량을 한 번 더 적용하지 않도록 Base 기준 위치를 갱신한다.
	// 열차 안 판정은 열차를 옮기기 전의 볼륨 위치로 한다. (bIgnorePlayerTriggers와 무관하게 태운다.)
	void MoveWithPassengers(const FVector& NewLocation);

	// true면 열차가 움직일 때 안에 있는 플레이어를 열차와 같은 순간에 같이 옮긴다. 끄면 캐릭터 이동 컴포넌트의 Base 추종에만 맡긴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Move", meta = (AllowPrivateAccess = "true"))
	bool bCarryPassengers = true;

	// 로컬 플레이어의 시야각 덮어쓰기를 켜거나 푼다. (비네트는 로컬 화면 효과이므로 로컬 조종 폰에만 적용한다.)
	// 끌 때는 켰던 컴포넌트를 기억해 그 컴포넌트에서 푼다. bImmediate가 true면 블렌드 없이 즉시 푼다.
	void SetTrainVisionRemoved(bool bRemoved, bool bImmediate = false);

	TWeakObjectPtr<UMetropiaVisionVignetteComponent> TrainVisionComponent;

	void PlayAMBSound();
	void StopAMBSound();
	
	FName GetMeshTagToHide() const;
	void UpdateMeshVisibility(bool bShouldHide);
	void UpdateShowOnTriggerMeshVisibility(bool bShouldShow);
	void MoveLightAlongSpline(AActor* LightActor, USplineComponent* LightSpline, const FRuntimeFloatCurve& MoveSpeedCurve,
							  float ElapsedTime, float& CurrentDistance, float DeltaTime);
	void UpdateEffectOnMove(float DeltaTime);

	// 적 스폰 지점으로 열차 출발 (구 OnMoveSplineTriggerBeginOverlap 내용)
	void StartDepartureToEnemySpawn();

	// 승차 문 닫기 시작 후 DepartureDelayAfterBackDoorClose초 뒤에 StartDepartureToEnemySpawn을 예약한다.
	void ScheduleDeparture();

	// 방향(bReverseDirection)에 따라 각 문의 Entry / Exit "역할"을 맡은 볼륨을 반환한다.
	UBoxComponent* GetBackEntryRoleVolume() const;
	UBoxComponent* GetBackExitRoleVolume() const;
	UBoxComponent* GetFrontEntryRoleVolume() const;
	UBoxComponent* GetFrontExitRoleVolume() const;

	// 승차 문 닫기 시작 후 열차 출발까지의 지연 시간 (초). 0이면 즉시 출발한다. (정방향 = Back 문, 역방향 = Front 문 기준)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float DepartureDelayAfterBackDoorClose = 1.f;

	FTimerHandle DepartureTimer;

	UFUNCTION()
	void OnMoveTimelineUpdate(float Alpha);
	
	UFUNCTION(BlueprintCallable, meta = (AllowPrivateAccess = "true"))
	void MoveTo(const FVector& TargetLocation);

	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Move", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", Units = "cm/s"))
	// float moveSpeed = 600.0f;
	
	void ResetLightElapsedValue();

	// lightActorA / lightActorB의 라이트 컴포넌트를 즉시 켜거나 끈다. (EndTargetPoint 도착 시 끄고, 재출발 시 다시 켠다.)
	void SetLightsEnabled(bool bEnabled);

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

	// 적 스폰 시 열차 창문(AMetropiaTrainWindow)을 깨뜨린다. 창문 액터는 BP_Train에 자식 액터로 배치한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Window", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMetropiaTrainWindowBreakComponent> TrainWindowBreakComponent;

	// 몬스터가 창문으로 뛰어들어 진입하는 연출. 켜져 있으면 창문은 몬스터가 부딪힌 순간에 깨진다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Window", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMetropiaTrainWindowEntryComponent> TrainWindowEntryComponent;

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
	
	// 열차 출발 시 켜서 감지된 모든 적을 사망시킬 트리거 박스 (레벨에 배치한 ATriggerBox를 인스턴스에서 지정한다.)
	// 평소(BeginPlay ~ 출발 전)에는 꺼져 있고, KillEnemiesInDepartureTrigger 실행 순간에만 켜진다. 비워두면 이 기능은 동작하지 않는다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "TrainArea|Departure", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ATriggerBox> DepartureKillTriggerBox;

	// DepartureKillTriggerBox의 충돌(Pawn Overlap)을 켜거나 끈다.
	void SetDepartureKillTriggerEnabled(bool bEnabled);

	// 열차 이동 경로 (레벨에 배치한 TargetPoint를 인스턴스에서 지정한다.)
	// Start -> Button -> EnemySpawn -> End 순서로 이동한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Path",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ATargetPoint> StartTargetPoint;    // 시작 지점 (MoveToStartPoint)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Path",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ATargetPoint> ButtonTargetPoint;   // 버튼(승차) 지점 (MoveToButtonPoint)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Path",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ATargetPoint> EnemySpawnTargetPoint; // 적 스폰 지점 (MoveToEnemySpawnPoint)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea|Path",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ATargetPoint> EndTargetPoint;      // 도착 지점 (MoveToEndPoint)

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

	// 스폰된 적을 모두 처치한 뒤 EndPoint로 이동하기까지의 지연 시간 (초). 0이면 즉시 이동한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainArea", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float MoveToEndPointAfterClearDelay = 2.f;

	// 적 전멸 시 호출되어 MoveToEndPointAfterClearDelay 뒤에 OnWaitMoveToPointTimerEnd를 실행한다.
	UFUNCTION()
	void OnAllEnemyDead();

	FTimerHandle EnemyClearMoveTimer;

	// 진입/이탈 트리거 ======================================
	// Entry 볼륨은 부모(AMetropiaCorridorBase)의 BackCharacterTriggerVolume / FrontCharacterTriggerVolume을 사용한다.
	// Exit 볼륨(아래 2개)만 TrainArea가 추가로 가진다.
	UFUNCTION()
	void OnBackExitTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBackExitTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnFrontExitTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnFrontExitTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 승차 / 하차 조건을 다시 평가해 Back / Front 문 타이머를 시작/유지/취소한다. (볼륨 오버랩, 점유 변화, 상태 전환 시 호출)
	void RefreshDoorTimers();

	// 각 문 타이머. 문이 승차 문이면 승차 조건, 하차 문이면 하차 조건을 따른다. (정방향 = Back 승차 / Front 하차)
	void UpdateBackEntryTimer();
	void UpdateFrontEntryTimer();

	// 승차 조건 : 승차 문이 열려 있고(출발 전), 승차 Entry 트리거와 CheckInsideTriggerVolume 안에 있으며, 승차 문턱(Exit)에는 없다.
	bool IsBoardingConditionMet() const;

	// 하차 조건 : 종점 도착 후, 하차 Entry 트리거를 지나갔고(래치), CheckInsideTriggerVolume 안에 없으며, 하차 문턱(Exit)에도 없다.
	bool IsAlightingConditionMet() const;

	// 하차 Entry 트리거 통과 래치 갱신. (AlightingScreenDoors가 지정되지 않은 열차의 폴백 경로)
	// 하차 대기 중 하차 Entry 볼륨에 닿으면 켠다. 열차 안으로 다시 들어오면 UpdateInsideOccupancy에서 끈다.
	void UpdateAlightingPassedLatch();

	// 유효한 하차 스크린도어가 하나라도 지정되어 있는지 여부. 지정된 열차는 스크린도어 접촉으로 하차를 판정한다.
	bool HasAlightingScreenDoors() const;

	// 하차 스크린도어들의 접촉 트리거를 켜거나 끈다. (종점 도착 후 켜고, 하차 완료 후 끈다.)
	void SetAlightingScreenDoorTriggersEnabled(bool bEnabled);

	// 하차 스크린도어 접촉 시 호출. 하차 대기 중이면 하차 래치를 켠다.
	UFUNCTION()
	void OnAlightingScreenDoorTouched(AMeropiaScreenDoorActor* ScreenDoor);

	// 플레이어가 CheckInsideTriggerVolume 안에 있는지 판정한다. (플레이어 Pawn 위치가 볼륨 안에 있는지로 판정. 충돌 채널 설정과 무관)
	bool IsPlayerInsideTrainVolume() const;

	// 플레이어 조종 폰이고 bIgnorePlayerTriggers가 꺼져 있을 때만 감지된 플레이어로 본다.
	bool IsDetectedPlayer(const AActor* Actor) const;

	// 점유 상태(bInsideTrain)를 갱신하고, 바뀌었으면 타이머를 다시 평가한다.
	void UpdateInsideOccupancy();

	// 타이머 만료 시 BP 이벤트 호출
	void OnBackEntryTimerEnd();
	void OnFrontEntryTimerEnd();

	// BeginPlay 시점에 이미 볼륨 안에 있는 플레이어를 반영한다.
	void InitTriggerOverlapState();

	// Back 쪽 (입장 문) Exit 볼륨: 안에 있는 동안 Back Entry 타이머가 돌지 않는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> BackExitTriggerVolume;

	// Front 쪽 (출구 문) Exit 볼륨: 안에 있는 동안 Front Entry 타이머가 돌지 않는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> FrontExitTriggerVolume;

	// 문 차단 전용 박스. 문이 닫히기 시작하면 Pawn 응답을 Block으로, 문이 열리면 Ignore로 바꾼다. (평소에는 아무것도 막지 않는다)
	// 트리거 볼륨은 항상 Overlap으로 남아 감지만 하므로, 트리거를 열차 안쪽으로 넓혀도 차단 범위가 바뀌지 않는다.
	// 배치 조건 (문이 닫히는 순간 플레이어와 겹치지 않게): 각 문의 두 트리거(Character / Exit)가 정방향 기준으로 서로 겹치는
	// 얇은 판 안에 두고, 통로 폭과 높이 전체를 덮는다. 문은 플레이어가 그 문의 Exit 역할 볼륨에서 완전히 벗어났을 때만 닫히므로
	// (승차·하차 모두), 두 트리거가 겹치는 판 안의 차단 박스는 정방향/역방향 어느 쪽에서 닫혀도 플레이어 캡슐과 겹치지 않는다.
	// 트리거를 넓힐 때도 문 쪽 경계(정방향 BackCharacter의 바깥 면, FrontExit의 바깥 면)는 이 판을 덮는 위치로 유지할 것.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> BackDoorBlockVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> FrontDoorBlockVolume;

	// BackCharacterTriggerVolume 진입 후 OnBackEntryDelayCompleted 호출까지의 지연 시간 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	float BackEntryDelay = 0.02f;

	// FrontCharacterTriggerVolume 진입 후 OnFrontEntryDelayCompleted 호출까지의 지연 시간 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	float FrontEntryDelay = 0.02f;

	FTimerHandle BackEntryTimer;
	FTimerHandle FrontEntryTimer;

	// 플레이어가 각 볼륨 안에 있는지 여부
	bool bInBackEntry = false;
	bool bInBackExit = false;
	bool bInFrontEntry = false;
	bool bInFrontExit = false;

	// 플레이어가 CheckInsideTriggerVolume(열차 내부) 안에 있는지 여부
	bool bInsideTrain = false;

	// 종점에서 하차하는 쪽 승강장의 스크린도어들. (레벨에 배치한 AMeropiaScreenDoorActor를 인스턴스에서 지정한다.)
	// 지정하면 종점 도착 후 이 스크린도어의 접촉 트리거에 플레이어가 닿는 것으로 하차를 판정하고,
	// 하차 Entry 역할 볼륨(정방향 = FrontCharacterTriggerVolume, 역방향 = BackExitTriggerVolume)은 충돌을 끈다.
	// 비워두면 기존처럼 하차 Entry 역할 볼륨 통과로 판정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "TrainArea|Door", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<AMeropiaScreenDoorActor>> AlightingScreenDoors;

	// 승차 문이 닫히기 시작했는지 여부. 한 번 닫힌 뒤에는 Back/Front 트리거에 다시 닿아도 승차 문 닫기 이벤트를 반복 호출하지 않는다.
	bool bBoardingDone = false;

	// 종점 도착 후 하차 Entry 트리거를 지나갔는지 여부 (래치). 열차 안으로 다시 들어오면 해제된다.
	bool bAlightingPassed = false;

	// 종점 도착 후 하차 대기 중인지 여부. OnAlightingDelayCompleted를 도착 전/중복으로 호출하지 않기 위한 플래그
	bool bWaitingForAlighting = false;

	// 하차 완료 알림. 종점 도착 후 한 번만 OnAlightingDelayCompleted를 호출한다.
	void NotifyPlayerAlighted();


public:
	void PlayTrainSound(FName SoundId);
	void PlayCameraShake(TSubclassOf<UCameraShakeBase> CameraShakeClass);
	void StartTrainRideCameraShake();
	// bImmediately가 false면 쉐이크의 복귀 시간 동안 원래 자리로 돌아온다. 액터가 사라질 때만 true로 끊는다. ( KAN-968 )
	void StopTrainRideCameraShake(bool bImmediately = false);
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
	
	// 도착 시 소리 ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName TrainArrivedSoundID;

	// 플레이어 진입 소리 ID. 시야각 덮어쓰기가 처음 적용될 때(승차 확정) 한 번 재생한다. 비워두면 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName PlayerEnterSoundID;

	// 플레이어 이탈 소리 ID. 시야각 덮어쓰기를 풀 때(종점에서 열차 볼륨을 벗어남) 한 번 재생한다. 비워두면 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea|Audio")
	FName PlayerExitSoundID;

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
