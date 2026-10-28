#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Curves/CurveFloat.h"
#include "MetropiaSpiderDescentComponent.generated.h"

class ACharacter;
class UCableComponent;
class UMaterialInstanceDynamic;
enum class ENetworkSmoothingMode : uint8;

UENUM(BlueprintType)
enum class EMetropiaSpiderDescentPhase : uint8
{
	Disabled,
	Hanging,
	Waiting,
	Descending,
	Landing,
	Finished,
	Cancelled,
	// 기존 상태의 저장된 숫자 값을 유지하도록 새 상태는 끝에 추가한다.
	Rotating
};

USTRUCT()
struct FMetropiaSpiderDescentState
{
	GENERATED_BODY()

	UPROPERTY()
	EMetropiaSpiderDescentPhase Phase = EMetropiaSpiderDescentPhase::Disabled;
	// 회전 압축으로 +180도와 -180도의 부호가 합쳐지지 않도록 각 축을 일반 수치로 복제한다.
	UPROPERTY()
	FVector HangingRotationAngles = FVector(0.f, 0.f, 180.f);
	UPROPERTY()
	FVector StartLocation = FVector::ZeroVector;
	UPROPERTY()
	FVector LandingLocation = FVector::ZeroVector;
	UPROPERTY()
	FVector AnchorLocation = FVector::ZeroVector;
	UPROPERTY()
	FVector ReleasedEnd = FVector::ZeroVector;
	UPROPERTY()
	float StartServerTime = 0.f;
	UPROPERTY()
	float ReleaseServerTime = 0.f;
	UPROPERTY()
	float WaitDuration = 0.f;
	UPROPERTY()
	float Duration = 5.5f;
	UPROPERTY()
	float FlipDuration = 1.1f;
	UPROPERTY()
	float LandingPause = 0.45f;
	UPROPERTY()
	bool bUseDescentFade = true;
	UPROPERTY()
	FVector2D FadeProgressRange = FVector2D(0.f, 1.f);
	UPROPERTY()
	FRichCurve FadeCurve;
};

// 천장 대기와 하강 연출을 관리하고, 착지 완료 후에만 기존 거미 AI를 깨운다.
UCLASS(ClassGroup=(Enemy), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaSpiderDescentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaSpiderDescentComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 천장 대기 후 트리거로 하강하고 착지 후 추격하는 기능을 사용합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="천장 대기 후 트리거로 하강하고 착지 후 추격하는 기능을 사용합니다."))
	bool bUseCeilingDescent = false;

	// 평균 하강 속도(cm/s)이며, 0이면 Descent Duration을 사용합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.0", Units="cm/s", ToolTip="평균 하강 속도(cm/s)이며, 0이면 Descent Duration을 사용합니다."))
	float DescentSpeed = 0.f;

	// Descent Speed가 0일 때 사용하는 하강 시간(초)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.5", Units="s", EditCondition="DescentSpeed <= 0.0", ToolTip="Descent Speed가 0일 때 사용하는 하강 시간(초)입니다."))
	float DescentDuration = 5.5f;

	// X축은 시간 진행률, Y축은 하강 위치 진행률(0~1)이며, 곡선 기울기로 속도를 조절합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="X축은 시간 진행률, Y축은 하강 위치 진행률(0~1)입니다. 기울기가 클수록 빠르게 내려옵니다. 전체 하강 시간은 기존 속도 또는 시간 설정을 사용하며, 빈 커브는 기존 가속·감속을 사용합니다. 발동 시 고정됩니다."))
	FRuntimeFloatCurve DescentCurve;

	// 하강 완료 후 자세를 되돌리는 기준 회전 시간(초)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.01", Units="s", ToolTip="하강 완료 후 자세를 되돌리는 기준 회전 시간(초)입니다."))
	float FlipDuration = 1.1f;

	// 회전 속도 배율이며, 실제 회전 시간은 Flip Duration을 이 값으로 나눕니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.2", UIMin="0.2", UIMax="5.0", ToolTip="회전 속도 배율이며, 실제 회전 시간은 Flip Duration을 이 값으로 나눕니다."))
	float FlipSpeedMultiplier = 1.f;

	// 하강과 회전 완료 후 추격을 시작하기 전 대기 시간(초)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.0", ToolTip="하강과 회전 완료 후 추격을 시작하기 전 대기 시간(초)입니다."))
	float LandingPause = 0.45f;

	// 하강 중 좌우 흔들림의 기준 크기(cm)이며, 0이면 위치 흔들림이 없습니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.0", ToolTip="하강 중 좌우 흔들림의 기준 크기(cm)이며, 0이면 위치 흔들림이 없습니다."))
	float SwayAmplitude = 12.f;

	// 거미의 시작 위치에서 천장 거미줄 고정점까지의 캐릭터 로컬 오프셋(cm)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="거미의 시작 위치에서 천장 거미줄 고정점까지의 캐릭터 로컬 오프셋(cm)입니다."))
	FVector CeilingAnchorOffset = FVector(0.f, 0.f, 150.f);

	// 천장 대기 시 기본 메시 자세에 더할 회전이며, +180도와 -180도는 복귀 방향이 반대입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="천장 대기 시 기본 메시 자세에 더할 회전이며, +180도와 -180도는 복귀 방향이 반대입니다."))
	FRotator HangingRotation = FRotator(0.f, 0.f, 180.f);

	// 거미줄 끝을 연결할 메시의 소켓 또는 본 이름입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="거미줄 끝을 연결할 메시의 소켓 또는 본 이름입니다."))
	FName WebSocketName = TEXT("Bip001-Pelvis");

	// 거미줄 연결 소켓 또는 본을 기준으로 한 끝점의 로컬 오프셋(cm)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ToolTip="거미줄 연결 소켓 또는 본을 기준으로 한 끝점의 로컬 오프셋(cm)입니다."))
	FVector WebEndOffset = FVector::ZeroVector;

	// 착지할 바닥을 찾기 위해 시작 위치에서 아래로 검사하는 최대 거리(cm)입니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="100.0", ToolTip="착지할 바닥을 찾기 위해 시작 위치에서 아래로 검사하는 최대 거리(cm)입니다."))
	float FloorTraceDistance = 5000.f;

	// 천장 대기 자세를 적용한 뒤 거미줄 시뮬레이션이 안정되도록 틱을 유지하는 시간(초)이며, 지나면 트리거 전까지 틱을 끕니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling", meta=(ClampMin="0.0", Units="s", ToolTip="천장 대기 자세를 적용한 뒤 거미줄 시뮬레이션이 안정되도록 틱을 유지하는 시간(초)이며, 지나면 트리거 전까지 틱을 끕니다."))
	float HangingCableSettleTime = 1.f;

	// 하강 중 몸통 머터리얼의 Opacity 페이드를 사용하며, 눈 발광은 변경하지 않습니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling|Fade", meta=(ToolTip="하강 중 몸통 머터리얼의 Opacity 페이드를 사용하며, 눈 발광은 변경하지 않습니다."))
	bool bUseDescentFade = true;

	// X는 페이드 시작, Y는 완료 하강 진행률(0~1)이며, Y가 X 이하이면 전체 구간을 사용합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling|Fade", meta=(EditCondition="bUseDescentFade", ClampMin="0.0", ClampMax="1.0", ToolTip="X는 페이드 시작, Y는 완료 하강 진행률(0~1)이며, Y가 X 이하이면 전체 구간을 사용합니다."))
	FVector2D FadeProgressRange = FVector2D(0.f, 1.f);

	// X축은 구간 내 페이드 진행률(0~1), Y축은 Opacity(0~1)이며, 하강 완료 시 1로 고정합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Ceiling|Fade", meta=(EditCondition="bUseDescentFade", ToolTip="X축은 구간 내 페이드 진행률(0~1), Y축은 Opacity(0~1)이며, 하강 완료 시 1로 고정합니다."))
	FRuntimeFloatCurve FadeCurve;

	// 부모 캐릭터의 사망용 동적 머티리얼 생성이 끝난 뒤 호출한다.
	void InitializeFadeMaterials();

	UFUNCTION(BlueprintPure, Category="Spider|Ceiling")
	EMetropiaSpiderDescentPhase GetPhase() const { return DescentState.Phase; }

	bool IsSuspended() const;
	void InitializeHanging();
	bool StartDescent(float ActivationDelay);
	void CancelDescent();
	FSimpleMulticastDelegate OnDescentFinished;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_DescentState();
	void EnterHangingIdle();
	void LeaveHangingIdle();
	void OnHangingCableSettled();
	bool CacheOwnerComponents();
	void SuspendMovement();
	void RestorePresentation();
	void UpdatePresentation(float DescentAlpha, float RotationAlpha);
	void UpdatePresentationFromState();
	void CacheFadeSettings();
	void UpdateDescentFade(float DescentAlpha);
	void RestoreFadeOpacity();
	void SetPhase(EMetropiaSpiderDescentPhase Phase);
	float GetServerTime() const;
	float EvaluateDescentProgress(float TimeAlpha) const;

	UPROPERTY(ReplicatedUsing=OnRep_DescentState)
	FMetropiaSpiderDescentState DescentState;
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;
	UPROPERTY(Transient)
	TObjectPtr<UCableComponent> Cable;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FadeMaterialInstances;
	TArray<float> OriginalFadeOpacities;
	// 서버가 발동 시 복사한 하강 커브이며, 이동 위치는 기존 캐릭터 이동 복제로 전달한다.
	FRichCurve ActiveDescentCurve;
	bool bFadeMaterialsReady = false;
	bool bHasAppliedFade = false;
	FVector OriginalMeshLocation = FVector::ZeroVector;
	FQuat OriginalMeshRotation = FQuat::Identity;
	ECollisionEnabled::Type OriginalCollision = ECollisionEnabled::QueryAndPhysics;
	bool bOriginalPauseAnims = false;
	bool bCached = false;
	// 천장 대기 중에는 틱이 자세를 다시 덮어쓰지 않으므로 클라이언트 네트워크 스무딩이 메시를 건드리지 못하게 끈다.
	TOptional<ENetworkSmoothingMode> OriginalSmoothingMode;
	FTimerHandle HangingCableSettleTimer;
};
