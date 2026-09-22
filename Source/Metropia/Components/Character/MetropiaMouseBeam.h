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

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	// Character가 가진 Weapon Skeletal Mesh를 넣어준다.
	void SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent);

	// 권총/총 장착 시 true, 해제/근접무기 장착 시 false.
	UFUNCTION(BlueprintCallable, Category="Mouse Beam")
	void SetBeamEnabled(bool bInEnabled);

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

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> BeamComponent = nullptr;
};
