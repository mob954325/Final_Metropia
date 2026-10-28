#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Metropia/CollisionChannels.h"
#include "MetropiaMouseBeam.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USkeletalMeshComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaMouseBeam : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaMouseBeam();

	// 레이저가 지금 켜져 있는가(확인용).
	bool IsBeamVisible() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	// Character가 가진 Weapon Skeletal Mesh를 넣어준다.
	void SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent);

	// 권총/총 장착 시 true, 해제/근접무기 장착 시 false.
	UFUNCTION(BlueprintCallable, Category="Mouse Beam")
	void SetBeamEnabled(bool bInEnabled);

	// 커서가 근접 금지 구역 안인지. 들어갈 때는 MinDistance, 나올 때는 MinDistance + Hysteresis를 기준으로 본다.
	// MinDistance가 0 이하면 구역이 없다. 월드 없이 테스트한다. ( KAN-944 )
	static bool ComputeInsideNoAimZone(bool bWasInside, float CursorDistance, float MinDistance, float Hysteresis);

	// 레이저 방향과 총열 방향 사이 각도(도). 둘 중 하나가 0 벡터면 0. ( KAN-944 )
	static float ComputeBeamBarrelDeviationDegrees(const FVector& BeamDirection, const FVector& BarrelForward);

	// 총열과 어긋난 레이저를 숨길지. 켜진 상태면 HideDegrees를 HideDelay초 넘게 넘어야 숨기고(반동처럼 잠깐 튀는 것은 무시),
	// 숨긴 상태면 ShowDegrees 이하로 맞아야 다시 켠다. InOutOverSeconds는 넘은 채로 지난 시간. HideDegrees가 0 이하면 끈다(false). ( KAN-944 )
	static bool ComputeHiddenOffBarrel(bool bWasHidden, float DeviationDegrees, float DeltaSeconds, float& InOutOverSeconds,
		float HideDegrees, float ShowDegrees, float HideDelay);

	// 화면에서 총구→총열 끝과 총구→레이저 끝이 이루는 각도(도). 둘 중 하나가 MinPixels보다 짧으면 잴 수 없어 -1. ( KAN-944 )
	static float ComputeScreenBendDegrees(const FVector2D& ScreenMuzzle, const FVector2D& ScreenBarrelTip, const FVector2D& ScreenBeamTip, float MinPixels);

	// 총열 방향의 좌우(yaw)만 레이저에 맞춘다. 위아래(pitch) 차이만 남겨, 몸이 늦게 도는 좌우 어긋남을 꺾임에서 뺀다. ( KAN-944 )
	static FVector AlignBarrelYawToBeam(const FVector& BeamDirection, const FVector& BarrelForward);

protected:
	virtual void BeginPlay() override;

private:
	void CreateBeamComponent();
	void UpdateBeam();
	void DeactivateBeam();
	bool CanUseBeam() const;

	// UMetropiaTargetDataUnderMouse와 같은 방식으로 마우스 목표 위치를 구한다.
	bool GetMouseTargetLocation(FVector& OutTargetLocation, FHitResult* OutCursorHit = nullptr) const;

	// 조준 계통 진단 표시. 콘솔에서 Metropia.DebugAim 1 로 켠다. 기본은 꺼져 있다.
	void DrawAimDiagnostics(const FHitResult& CursorHit, const FVector& TargetLocation, const FVector& BeamStart) const;

	bool IsOwnerLocallyControlled() const;

	// 플레이어 눈에 보이는 레이저-총열 꺾임(도). 화면 각도와 3D 각도 중 큰 값. 화면에 못 찍으면 3D 각도. ( KAN-944 )
	float MeasureVisibleBendDegrees(const FVector& BeamStart, const FVector& BeamDirection, const FVector& BarrelForward) const;

private:
	// BP에서 NS_Beam_Lazer를 넣는다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	TObjectPtr<UNiagaraSystem> BeamSystem = nullptr;

	// 실제 발사 소켓과 반드시 같은 소켓 이름을 써야 한다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	FName MuzzleSocketName = TEXT("MuzzleSocket");

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	float BeamRange = 10000.0f;

	// RangedAttack과 조준 방향을 정확히 맞추려면 false여야 한다.
	// true로 바꾸면 탑다운용 수평 레이저가 되지만 실제 발사 방향과 달라질 수 있다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bUseMuzzleHeightForAim = false;

	// 로컬 플레이어만 마우스 커서가 있으므로 기본 true.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bOnlyLocalPlayer = true;

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bBeamEnabled = false;

	// UMetropiaTargetDataUnderMouse와 맞춰 MouseAim을 쓴다. 조준 전용 바닥판(MouseAimOnly
	// 프로파일)만 이 채널을 막는다. Visibility로 두면 그 판을 통과해 조준점이 갈라진다.
	// BP_MannequinCharacter는 이미 MouseAim으로 덮어쓰고 있었고, 여기 기본값만 낡아 있었다. ( 260917 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam|Trace")
	TEnumAsByte<ECollisionChannel> MouseTraceChannel = ECC_MouseAim;

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam|Debug")
	bool bDrawDebugBeam = false;

	// 커서가 캐릭터의 MinAimDistance 안에 들어가 레이저가 꺼진 뒤, 이만큼(cm) 더 밖으로 나가야 다시 켠다.
	// 경계에서 커서가 조금씩 흔들릴 때 레이저가 깜빡이지 않게 한다. ( KAN-944 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", UIMin="0.0", UIMax="50.0", ForceUnits="cm"))
	float NoAimZoneHysteresis = 15.f;

	// 레이저 방향과 실제 총열 방향이 이 각도(도)보다 벌어지면 레이저를 그리지 않는다. 0이면 검사하지 않는다. ( KAN-944 )
	// 레이저는 늘 커서에서 끝나므로, 총이 그쪽을 못 보는 곳(아주 가까운 바닥)에서는 총구에서 꺾인 선이 된다. 그 선은 보여주지 않는다.
	// 화면에서 잰 각도다(플레이어가 보는 꺾임). 3D 10도 기준으로는 꺾인 레이저가 찰나에 보였다.
	// 낮출수록 꺾임에 엄격하고, 레이저가 꺼지는 구역이 넓어진다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", ClampMax="90.0", UIMin="0.0", UIMax="90.0"))
	float MaxBeamBarrelDeviationDegrees = 6.f;

	// 꺼진 레이저는 총열과 이 각도(도) 이하로 맞아야 다시 켠다. 위 값보다 작게 두어 경계에서 깜빡이지 않게 한다. ( KAN-944 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", ClampMax="90.0", UIMin="0.0", UIMax="90.0"))
	float BeamBarrelReshowDegrees = 3.f;

	// 조준 리그가 총을 잡은 무기는 레이저가 실제 총열 방향으로 나간다. 그 총열이 조준 방향에서 이 각도(도, 수평)보다
	// 벗어난 프레임에는 총열 대신 조준 방향으로 쏜다. 몸이 한 번에 크게 돌 때 총 포즈가 1~2프레임 따라오지 못해
	// 레이저가 엉뚱한 쪽으로 튀었다. ( 261027 : KAN-1086 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", ClampMax="180.0", UIMin="0.0", UIMax="90.0"))
	float MaxRigBarrelBeamDeviationDegrees = 30.f;

	// 사격 직후 이 시간(초) 동안만 아래 지연을 쓴다. 그 밖에서는 꺾인 그 프레임에 바로 끈다. ( KAN-944 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", UIMin="0.0", UIMax="1.0", ForceUnits="s"))
	float BeamRecoilGraceSeconds = 0.3f;

	// 사격 직후에는 이 시간(초)보다 오래 어긋나야 끈다. 반동으로 총이 잠깐 튈 때 레이저가 깜빡이지 않게 한다. ( KAN-944 )
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", UIMin="0.0", UIMax="0.5", ForceUnits="s"))
	float BeamOffBarrelHideDelay = 0.12f;

	// 커서가 이 거리(cm)보다 멀면 좌우 어긋남으로는 끄지 않는다. 위아래 꺾임만 본다. ( KAN-944 )
	// 멀리 겨눈 채 마우스를 빨리 돌리면 몸이 따라오는 동안 총열이 좌우로 잠깐 늦는데, 그걸로 레이저가 꺼졌다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam", meta=(ClampMin="0.0", UIMin="0.0", UIMax="500.0", ForceUnits="cm"))
	float BeamYawGuardDistance = 200.f;

	// 총열과 어긋나 레이저를 끈 상태인지, 그리고 어긋난 채 지난 시간(초).
	bool bHiddenOffBarrel = false;
	float OffBarrelSeconds = 0.f;

	// 커서가 근접 금지 구역 안이라 레이저를 끈 상태인지(히스테리시스용).
	bool bInsideNoAimZone = false;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> BeamComponent = nullptr;
};
